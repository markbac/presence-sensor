#include "check.h"
#include "wifi_logic.h"

static void testAccessLimits() {
  Access a;
  CHECK(setAccess(a, "wifi_ssid", "My home network").ok && a.ssid == "My home network");
  CHECK(!setAccess(a, "wifi_ssid", std::string(33, 'a')).ok && a.ssid == "My home network");
  CHECK(setAccess(a, "wifi_ssid", "").ok && a.ssid.empty());  // back to the unit's own Wi-Fi
  CHECK(!setAccess(a, "wifi_password", "seven77").ok);
  CHECK(setAccess(a, "wifi_password", "eight888").ok);
  CHECK(!setAccess(a, "wifi_password", std::string(64, 'a')).ok);
  CHECK(setAccess(a, "wifi_password", "").ok);  // an open network
  CHECK(!setAccess(a, "web_password", "").ok && !setAccess(a, "web_password", "short9999").ok);
  CHECK(setAccess(a, "web_password", "longenough").ok && a.webPassword == "longenough");
  CHECK(!setAccess(a, "web_password", "tab\tinside it").ok);
  CHECK(!isAccessKey("close_cm") && isAccessKey("wifi_ssid"));
}

static void testRefusalNeverRepeatsThePassword() {
  Access a;
  SetResult r = setAccess(a, "wifi_password", "seven77");
  CHECK(r.message.find("seven77") == std::string::npos);
}

static void testUnitAddress() {
  const uint8_t mac[6] = {1, 2, 3, 4, 0xAB, 0x0C};
  CHECK(unitAddress("Bedroom", mac) == "bedroom-ab0c");
  CHECK(unitAddress(std::string(31, 'x'), mac) == std::string(26, 'x') + "-ab0c");  // names are limited to 31
  CHECK(unitAddress("-x-", mac) == "x-ab0c");
  CHECK(unitAddress("---", mac) == "sensor-ab0c");
}

static void testLogin() {
  CHECK(loginIsGood("Basic YWRtaW46c2VjcmV0cGFzcw==", "secretpass"));   // admin:secretpass
  CHECK(!loginIsGood("Basic YWRtaW46c2VjcmV0cGFzcw==", "secretpasz"));
  CHECK(!loginIsGood("Basic YWRtaW46c2VjcmV0cGFzcw==", "secretpass1"));
  CHECK(loginIsGood("Basic YTpiOmNiOmNiOmNiOmM=", "b:cb:cb:cb:c"));     // a password with colons
  CHECK(!loginIsGood("", "secretpass") && !loginIsGood("Basic ", "secretpass"));
  CHECK(!loginIsGood("Basic !!!!", "secretpass") && !loginIsGood("Bearer YWRtaW46", ""));
  CHECK(!loginIsGood("Basic YWRtaW46", ""));  // no password set: nobody gets in
}

static void testOwnWifiWithoutHomeNetwork() {
  WifiPolicy p;
  WifiPolicy::Want w = p.update(false, false, 0);
  CHECK(w.ownWifi && !w.join);
  CHECK(p.update(false, false, 10000000).ownWifi);
}

static void testJoinsHomeNetwork() {
  WifiPolicy p;
  WifiPolicy::Want w = p.update(true, false, 0);
  CHECK(!w.ownWifi && w.join);
  CHECK(!p.update(true, false, 14999).join);
  CHECK(p.update(true, false, 15000).join);  // tries again
  CHECK(!p.update(true, true, 20000).join && !p.update(true, true, 20001).ownWifi);
}

static void testFallsBackToOwnWifi() {
  WifiPolicy p;
  p.update(true, false, 0);
  CHECK(!p.update(true, false, 59999).ownWifi);
  CHECK(p.update(true, false, 60000).ownWifi);
  // Joining disturbs a phone on the unit's own Wi-Fi, so it tries less often.
  p.update(true, false, 60001);
  CHECK(!p.update(true, false, 100000).join);
  CHECK(p.update(true, false, 200000).join);
  // Back on the home network: stays on for a minute, then switches off.
  CHECK(p.update(true, true, 210000).ownWifi);
  CHECK(p.update(true, true, 269999).ownWifi);
  CHECK(!p.update(true, true, 270000).ownWifi);
  // Lost again: a fresh minute before falling back.
  CHECK(p.update(true, false, 300000).join);
  CHECK(!p.update(true, false, 359999).ownWifi);
  CHECK(p.update(true, false, 360000).ownWifi);
}

int main() {
  testAccessLimits();
  testRefusalNeverRepeatsThePassword();
  testUnitAddress();
  testLogin();
  testOwnWifiWithoutHomeNetwork();
  testJoinsHomeNetwork();
  testFallsBackToOwnWifi();
  return checkResult();
}
