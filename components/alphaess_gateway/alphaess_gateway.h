#pragma once
#include <array>
#include <atomic>
#include <string>
#include "esphome/core/component.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esphome/components/web_server_base/web_server_base.h"
#include "web_config.h"
#include "esphome/components/wifi/wifi_component.h"
#include "http_request_body.h"
#include "firmware_policy.h"
#include "alpha_profile.h"
#include "day_energy.h"
#include "alpha_day_energy.h"
#include "mqtt_client.h"
#ifdef USE_ALPHAESS2MQTT_UPDATE
#include "esphome/components/http_request/update/http_request_update.h"
#endif
#include "modbus_tcp.h"
#include "acthor_http.h"
#include "modbus_proxy.h"

namespace esphome::alphaess_gateway {
class Gateway : public PollingComponent, public AsyncWebHandler, public wifi::WiFiScanResultsListener {
 public:
  void set_endpoint(unsigned i, const std::string &host, uint16_t port, uint8_t unit);
  void set_connected(unsigned i, binary_sensor::BinarySensor *s) { endpoints_[i].connected = s; }
  void set_diagnostic(unsigned i, text_sensor::TextSensor *s) { endpoints_[i].diagnostic = s; }
  void set_value(unsigned i, unsigned field, sensor::Sensor *s) { endpoints_[i].values[field] = s; }
  void setup() override;
  void loop() override;
  void update() override;
  void dump_config() override;
  void on_wifi_scan_results(const wifi::wifi_scan_vector_t<wifi::WiFiScanResult> &results) override;
  float get_setup_priority() const override { return setup_priority::WIFI + 1.0f; }
  bool canHandle(AsyncWebServerRequest *request) const override;
  void handleRequest(AsyncWebServerRequest *request) override;
  void handleBody(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) override;
#ifdef USE_ALPHAESS2MQTT_UPDATE
  void set_firmware_update(http_request::HttpRequestUpdate *v) { firmware_update_ = v; }
#endif

 protected:
  struct Snapshot {
    std::array<double, telemetry::COUNT> values{};
    uint32_t valid=0, attempted=0, required=0;
    modbus::TransportState state = modbus::TransportState::IO;
    uint8_t exception = 0;
    uint32_t generation = 0;
    uint32_t duration_ms = 0;
    unsigned http_status = 0;
    const char *detail = nullptr;
  };
  struct Endpoint {
    std::string host = "0.0.0.0";
    uint16_t port = 502;
    uint8_t unit = 1;
    binary_sensor::BinarySensor *connected = nullptr;
    text_sensor::TextSensor *diagnostic = nullptr;
    std::array<sensor::Sensor *, telemetry::COUNT> values{};
    QueueHandle_t requests = nullptr;
    QueueHandle_t snapshots = nullptr;
    TaskHandle_t task = nullptr;
  };
  struct Worker { Gateway *owner = nullptr; unsigned index = 0; };
  static void worker_entry_(void *argument);
  void worker_(unsigned index);
  void alpha_proxy_();
  QueueHandle_t proxy_snapshots_=nullptr;
  proxy::Stats proxy_stats_;
  web::Proxy proxy_config_;
  std::atomic<uint32_t> proxy_station_ip_{0};
  void publish_(unsigned index, const Snapshot &snapshot);
  void invalidate_(unsigned index, const char *reason);
  std::array<Endpoint, 2> endpoints_{};
  std::array<Worker, 2> workers_{};
  std::atomic<bool> wifi_ready_{false};
  std::atomic<uint32_t> generation_{0};
  struct DeviceView {
    std::array<double, telemetry::COUNT> values{};
    std::array<uint32_t, telemetry::COUNT> observed{};
    uint32_t valid=0, known=0;
    uint32_t attempts = 0, successes = 0, failures = 0, last_ok_ms = 0, duration_ms = 0;
    bool have_values = false, connected = false;
    uint8_t exception = 0;
    unsigned http_status = 0;
    std::string message = "Nicht eingerichtet";
  };
  std::array<DeviceView, 2> views_{};
  SemaphoreHandle_t web_mutex_ = nullptr;
  struct ScanNetwork { std::string ssid; int rssi; bool secured; };
  std::vector<ScanNetwork> scan_networks_;
  std::atomic<bool> scan_requested_{false};
  bool scan_busy_=false; uint32_t scan_started_=0; std::string scan_error_;
  void scan_tick_();
  std::string scan_json_();
  web::Config config_;
  bool acthor_http_ = true;
  web::HttpRequestBody request_body_;
  AsyncWebServerRequest *body_request_ = nullptr;
  std::string csrf_, boot_message_;
  std::atomic<bool> restart_requested_{false}, paused_{false};
  uint32_t restart_at_ = 0;
  bool web_wifi_connected_ = false;
  std::string web_ssid_, web_ip_, web_ap_ssid_;
  int web_rssi_ = 0;
  void init_web_();
  void web_tick_();
  std::string status_json_();
  std::string config_json_(const web::Config &config, bool secrets);
  bool decode_config_(const std::string &body, const web::Config &old, web::Config &out, std::string &error);
  bool save_config_(const web::Config &config);
  void serve_json_(AsyncWebServerRequest *request, int code, const std::string &body);
  firmware::Candidate firmware_state_;
  std::string firmware_message_ = "Noch keine Updatepruefung", firmware_expected_;
  float firmware_progress_ = 0;
  int firmware_action_ = 0;
  uint32_t firmware_check_started_ = 0;
#ifdef USE_ALPHAESS2MQTT_UPDATE
  http_request::HttpRequestUpdate *firmware_update_ = nullptr;
#endif
  void firmware_setup_();
  void firmware_tick_();
  void firmware_changed_();
  bool firmware_request_(bool install, const std::string &version, std::string &error);
  std::string firmware_json_();
  esp_mqtt_client_handle_t mqtt_client_=nullptr;
  std::atomic<bool> mqtt_connected_{false}, mqtt_rebuild_{false};
  std::atomic<uint32_t> mqtt_connections_{0}, mqtt_errors_{0};
  std::string mqtt_id_, mqtt_will_topic_;
  web::Mqtt mqtt_config_;
  uint32_t mqtt_seen_connection_=0, mqtt_next_start_=0, mqtt_last_publish_=0, mqtt_queued_=0, mqtt_dropped_=0;
  bool mqtt_started_=false;
  telemetry::DayEnergy day_energy_;
  telemetry::SupplyEnergy supply_energy_;
  telemetry::AlphaDayEnergy alpha_day_energy_;
  uint32_t alpha_energy_signature_=0;
  uint32_t energy_tick_at_=0, energy_saved_at_=0;
  bool energy_save_failed_=false, energy_restored_=false;
  static void mqtt_event_(void *arg, esp_event_base_t base, int32_t event, void *data);
  void mqtt_tick_();
  void energy_tick_();
  bool field_fresh_(const DeviceView &view, unsigned field, uint32_t now) const;
};
}  // namespace esphome::alphaess_gateway
