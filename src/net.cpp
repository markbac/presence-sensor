#include "net.h"

#include <Arduino.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <esp_http_server.h>
#include <esp_mac.h>

#include <deque>
#include <memory>
#include <mutex>

#include "commands.h"
#include "line_reader.h"
#include "web_page.h"

namespace {

constexpr uint32_t kReplyWaitMs = 1500;
constexpr size_t kMaxBody = 1024, kMaxWaiting = 4;

Access details;
std::string address;
WifiPolicy policy;
bool started = false, ownWifi = false;

// The server has its own task. It leaves a request here, and the main loop runs it.
struct Job {
  std::string line;       // a command, or
  JsonDocument changes;   // settings to change, when the line is empty
  std::string reply;
  bool done = false, late = false;
  SemaphoreHandle_t ready = xSemaphoreCreateBinary();
  ~Job() { vSemaphoreDelete(ready); }
};
std::mutex guard;  // for the four below, and for `done`, `late` and `reply` in a job
std::deque<std::shared_ptr<Job>> waiting;
std::string lateReply;
bool latePending = false;

void finish(const std::shared_ptr<Job> &job, const JsonDocument &doc) {
  std::lock_guard<std::mutex> lock(guard);
  serializeJson(doc, job->reply);
  job->done = true;
  if (job->late) {
    lateReply = job->reply;
    latePending = false;
  }
  xSemaphoreGive(job->ready);
}

void send(httpd_req_t *request, const char *status, const std::string &body) {
  httpd_resp_set_status(request, status);
  httpd_resp_set_type(request, "application/json");
  httpd_resp_set_hdr(request, "Cache-Control", "no-store");
  httpd_resp_send(request, body.data(), body.size());
}

void refuse(httpd_req_t *request, const char *status, const char *error, const char *message) {
  JsonDocument doc;
  doc["ok"] = false;
  doc["error"] = error;
  doc["message"] = message;
  std::string body;
  serializeJson(doc, body);
  send(request, status, body);
}

std::string header(httpd_req_t *request, const char *name) {
  size_t length = httpd_req_get_hdr_value_len(request, name);
  if (!length) return "";
  std::string value(length + 1, '\0');
  if (httpd_req_get_hdr_value_str(request, name, value.data(), value.size()) != ESP_OK) return "";
  value.resize(length);
  return value;
}

bool allowed(httpd_req_t *request) {
  if (loginIsGood(header(request, "Authorization"), details.webPassword)) return true;
  httpd_resp_set_hdr(request, "WWW-Authenticate", "Basic realm=\"Presence sensor\"");
  refuse(request, "401 Unauthorized", "login", "Log in with the unit's password");
  return false;
}

const char *statusFor(const std::string &reply) {
  JsonDocument doc;
  if (deserializeJson(doc, reply)) return "500 Internal Server Error";
  if (doc["ok"]) return "200 OK";
  std::string error = doc["error"] | "";
  if (error == "save") return "500 Internal Server Error";
  if (error == "busy") return "409 Conflict";
  return "400 Bad Request";
}

// Hands the job to the main loop and waits a short time. A learn takes 10 s, so its reply is fetched later.
esp_err_t run(httpd_req_t *request, const std::shared_ptr<Job> &job) {
  {
    std::unique_lock<std::mutex> lock(guard);
    if (waiting.size() >= kMaxWaiting) {
      lock.unlock();
      refuse(request, "503 Service Unavailable", "busy", "Too many requests at once. Try again");
      return ESP_OK;
    }
    waiting.push_back(job);
  }
  xSemaphoreTake(job->ready, pdMS_TO_TICKS(kReplyWaitMs));
  std::string reply;
  {
    std::lock_guard<std::mutex> lock(guard);
    if (job->done) {
      reply = job->reply;
    } else {
      job->late = latePending = true;
      lateReply.clear();
    }
  }
  if (reply.empty()) send(request, "202 Accepted", "{\"ok\":true,\"pending\":true}");
  else send(request, statusFor(reply), reply);
  return ESP_OK;
}

template <const char *Line>
esp_err_t getCommand(httpd_req_t *request) {
  if (!allowed(request)) return ESP_OK;
  auto job = std::make_shared<Job>();
  job->line = Line;
  return run(request, job);
}

// Another web site cannot send this content type without permission, which the unit never gives.
bool readBody(httpd_req_t *request, JsonDocument &doc) {
  if (header(request, "Content-Type").rfind("application/json", 0) != 0) {
    refuse(request, "415 Unsupported Media Type", "value", "Send JSON, with Content-Type: application/json");
    return false;
  }
  if (request->content_len == 0 || request->content_len > kMaxBody) {
    refuse(request, "413 Content Too Large", "value", "The body must be 1 to 1024 bytes");
    return false;
  }
  std::string body(request->content_len, '\0');
  for (size_t got = 0; got < body.size();) {
    int count = httpd_req_recv(request, body.data() + got, body.size() - got);
    if (count <= 0) return false;
    got += count;
  }
  if (!deserializeJson(doc, body) && doc.is<JsonObject>()) return true;
  refuse(request, "400 Bad Request", "value", "The body must be one JSON object");
  return false;
}

esp_err_t postSettings(httpd_req_t *request) {
  if (!allowed(request)) return ESP_OK;
  auto job = std::make_shared<Job>();
  if (!readBody(request, job->changes)) return ESP_OK;
  return run(request, job);
}

esp_err_t postCommand(httpd_req_t *request) {
  if (!allowed(request)) return ESP_OK;
  JsonDocument body;
  if (!readBody(request, body)) return ESP_OK;
  auto job = std::make_shared<Job>();
  job->line = body["command"] | "";
  if (job->line.empty() || job->line.size() > LineReader::kMaxLength) {
    refuse(request, "400 Bad Request", "command", "Send {\"command\":\"...\"} with at most 96 characters");
    return ESP_OK;
  }
  return run(request, job);
}

esp_err_t getResult(httpd_req_t *request) {
  if (!allowed(request)) return ESP_OK;
  std::string reply;
  bool pending;
  {
    std::lock_guard<std::mutex> lock(guard);
    reply = lateReply;
    pending = latePending;
  }
  if (pending) send(request, "202 Accepted", "{\"ok\":true,\"pending\":true}");
  else if (reply.empty()) refuse(request, "404 Not Found", "command", "No command has a reply waiting");
  else send(request, statusFor(reply), reply);
  return ESP_OK;
}

esp_err_t getPage(httpd_req_t *request) {
  if (!allowed(request)) return ESP_OK;
  httpd_resp_set_type(request, "text/html; charset=utf-8");
  httpd_resp_set_hdr(request, "Content-Encoding", "gzip");
  httpd_resp_set_hdr(request, "Cache-Control", "no-cache");
  httpd_resp_set_hdr(request, "X-Frame-Options", "DENY");
  return httpd_resp_send(request, reinterpret_cast<const char *>(kWebPage), sizeof kWebPage);
}

constexpr char kStatus[] = "status", kGet[] = "get";

void startServer() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.stack_size = 8192;
  config.max_open_sockets = 4;
  config.max_req_hdr_len = 2048;  // browsers send long headers
  config.lru_purge_enable = true;
  config.recv_wait_timeout = config.send_wait_timeout = 3;
  httpd_handle_t server = nullptr;
  if (httpd_start(&server, &config) != ESP_OK) {
    Serial.println("# web: the server did not start");
    return;
  }
  const httpd_uri_t routes[] = {
      {"/", HTTP_GET, getPage, nullptr},
      {"/api/status", HTTP_GET, getCommand<kStatus>, nullptr},
      {"/api/settings", HTTP_GET, getCommand<kGet>, nullptr},
      {"/api/settings", HTTP_POST, postSettings, nullptr},
      {"/api/command", HTTP_POST, postCommand, nullptr},
      {"/api/result", HTTP_GET, getResult, nullptr},
  };
  for (const httpd_uri_t &route : routes) httpd_register_uri_handler(server, &route);
}

void pollWifi() {
  bool connected = WiFi.STA.hasIP();  // WiFi.status() misses some lost connections
  WifiPolicy::Want want = policy.update(!details.ssid.empty(), connected, millis());
  if (want.ownWifi != ownWifi) {
    ownWifi = want.ownWifi;
    if (ownWifi) WiFi.softAP(address.c_str(), details.webPassword.c_str());
    else WiFi.softAPdisconnect(true);
    Serial.printf("# wifi: own network %s\n", ownWifi ? "on" : "off");
  }
  if (want.join) WiFi.begin(details.ssid.c_str(), details.password.empty() ? nullptr : details.password.c_str());
}

void runJob() {
  std::shared_ptr<Job> job;
  {
    std::lock_guard<std::mutex> lock(guard);
    if (waiting.empty()) return;
    job = waiting.front();
    waiting.pop_front();
  }
  Commands::Reply reply = [job](const JsonDocument &doc) { finish(job, doc); };
  if (job->line.empty()) Commands::change(job->changes.as<JsonObjectConst>(), reply);
  else Commands::run(job->line, reply);
}

}  // namespace

void Net::begin(const Settings &s, const Access &a) {
  details = a;
  uint8_t mac[6] = {};
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  address = unitAddress(s.name, mac);
  WiFi.persistent(false);         // the unit keeps the details itself
  WiFi.setAutoReconnect(false);   // WifiPolicy decides when
  WiFi.setHostname(address.c_str());
  WiFi.mode(WIFI_STA);
  started = true;
  pollWifi();
  startServer();
  if (MDNS.begin(address.c_str())) MDNS.addService("http", "tcp", 80);
}

void Net::poll() {
  if (!started) return;
  pollWifi();
  runJob();
}

Net::State Net::state() {
  bool connected = started && WiFi.STA.hasIP();
  return {connected, ownWifi, address, connected ? WiFi.localIP().toString().c_str() : ""};
}
