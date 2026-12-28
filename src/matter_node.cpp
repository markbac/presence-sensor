#include "matter_node.h"

#include <Matter.h>
#include <app/clusters/air-quality-server/air-quality-server.h>
#include <app/util/attribute-storage.h>

#include <cmath>
#include <memory>

using namespace chip::app::Clusters;

namespace {

// The Arduino library has no CO2 sensor, so this one is built from the parts underneath it.
class MatterAir : public MatterEndPoint {
 public:
  bool begin() {
    using namespace esp_matter;
    namespace co2 = cluster::carbon_dioxide_concentration_measurement;
    namespace levels = cluster::air_quality::feature;

    endpoint::air_quality_sensor::config_t config;
    endpoint_t *endpoint = endpoint::air_quality_sensor::create(node::get(), &config, ENDPOINT_FLAG_NONE, this);
    if (!endpoint) return false;
    setEndPointId(endpoint::get_id(endpoint));

    cluster_t *quality = cluster::get(endpoint, AirQuality::Id);
    if (!quality || levels::fair::add(quality) != ESP_OK || levels::moderate::add(quality) != ESP_OK ||
        levels::very_poor::add(quality) != ESP_OK)
      return false;

    co2::config_t co2Config;  // in air, in ppm
    co2Config.delegate = nullptr;
    co2Config.feature_flags = cluster::concentration_measurement::feature::numeric_measurement::get_id();
    return started_ = co2::create(endpoint, &co2Config, CLUSTER_FLAG_SERVER) != nullptr;
  }

  bool setCo2(int ppm) {
    if (!started_) return false;
    esp_matter_attr_val_t value = esp_matter_nullable_float(nullable<float>(static_cast<float>(ppm)));
    return updateAttributeVal(CarbonDioxideConcentrationMeasurement::Id,
                                 CarbonDioxideConcentrationMeasurement::Attributes::MeasuredValue::Id, &value);
  }

  // The level is kept by the cluster's own server, not as an ordinary attribute. That server needs a running endpoint.
  bool setLevel(AirLevel level) {
    using Feature = AirQuality::Feature;
    if (!started_) return false;
    esp_matter::lock::ScopedChipStackLock lock(portMAX_DELAY);
    if (!server_) {
      if (!emberAfContainsServer(getEndPointId(), AirQuality::Id)) return false;
      auto server = std::make_unique<AirQuality::Instance>(
          getEndPointId(), chip::BitMask<Feature>(Feature::kFair, Feature::kModerate, Feature::kVeryPoor));
      if (server->Init() != CHIP_NO_ERROR) return false;
      server_ = std::move(server);
    }
    return server_->UpdateAirQuality(static_cast<AirQuality::AirQualityEnum>(level)) ==
           chip::Protocols::InteractionModel::Status::Success;
  }

  bool attributeChangeCB(uint16_t, uint32_t, uint32_t, esp_matter_attr_val_t *) override { return true; }

 private:
  bool started_ = false;
  std::unique_ptr<AirQuality::Instance> server_;
};

MatterOccupancySensor roomEp, closeEp;
MatterTemperatureSensor temperatureEp;
MatterHumiditySensor humidityEp;
MatterLightSensor lightEp;
MatterAir airEp;

bool started = false, hasClose = false, hasLight = false, hasAir = false;
float sentC = NAN, sentRh = NAN, sentLux = NAN;
int sentCo2 = -1;
AirLevel sentLevel = AirLevel(0);  // unknown
uint32_t airTriedMs = 0;

bool create(Ep ep) {
  switch (ep) {
    case Ep::Room: return roomEp.begin(false);
    case Ep::Temperature: return temperatureEp.begin(0.0);
    case Ep::Humidity: return humidityEp.begin(0.0);
    case Ep::Light: return hasLight = lightEp.begin(1.0);
    case Ep::Close: return hasClose = closeEp.begin(false);
    case Ep::Air: return hasAir = airEp.begin();
  }
  return false;
}

}  // namespace

void Node::begin(const Settings &s, const std::vector<Ep> &endpoints) {
  if (started) return;
  Matter.selectNetwork(MATTER_NETWORK_THREAD);  // must come before the first endpoint
  Matter.setDeviceName(s.name.c_str());
  for (Ep ep : endpoints)
    if (!create(ep)) Serial.printf("# matter: endpoint %d could not be created\n", static_cast<int>(ep));
  Matter.begin();
  started = true;
}

bool Node::running() { return started; }

void Node::room(bool occupied) {
  if (started) roomEp.setOccupancy(occupied);  // the library sends changes only
}

void Node::close(bool occupied) {
  if (started && hasClose) closeEp.setOccupancy(occupied);
}

void Node::climate(float tempC, float humidity) {
  if (!started) return;
  if (worthSending(sentC, tempC, 0.1f) && temperatureEp.setTemperature(tempC)) sentC = tempC;
  if (worthSending(sentRh, humidity, 1.0f) && humidityEp.setHumidity(humidity)) sentRh = humidity;
}

void Node::light(float lux) {
  if (started && hasLight && luxWorthSending(sentLux, lux) && lightEp.setIlluminance(luxToSend(lux))) sentLux = lux;
}

void Node::air(int co2ppm) {
  static constexpr uint32_t kEveryMs = 5000;  // so that a failure is not repeated in every pass of the loop
  if (!started || !hasAir || co2ppm < 0 || millis() - airTriedMs < kEveryMs) return;
  airTriedMs = millis();
  if (co2WorthSending(sentCo2, co2ppm) && airEp.setCo2(co2ppm)) sentCo2 = co2ppm;
  AirLevel level = airLevel(static_cast<uint16_t>(co2ppm));
  if (level != sentLevel && airEp.setLevel(level)) sentLevel = level;
}

bool Node::paired() { return started && Matter.isDeviceCommissioned(); }
bool Node::online() { return started && Matter.isDeviceConnected(); }
String Node::code() { return started ? Matter.getManualPairingCode() : String(); }
void Node::unpair() {
  if (started) Matter.decommission();
}
