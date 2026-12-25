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
#include "modbus_tcp.h"

namespace esphome::alphaess_gateway {
class Gateway : public PollingComponent {
 public:
  void set_endpoint(unsigned i, const std::string &host, uint16_t port, uint8_t unit);
  void set_connected(unsigned i, binary_sensor::BinarySensor *s) { endpoints_[i].connected = s; }
  void set_diagnostic(unsigned i, text_sensor::TextSensor *s) { endpoints_[i].diagnostic = s; }
  void set_value(unsigned i, unsigned field, sensor::Sensor *s) { endpoints_[i].values[field] = s; }
  void setup() override;
  void loop() override;
  void update() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::AFTER_WIFI; }

 protected:
  struct Snapshot {
    std::array<uint16_t, 6> values{};
    modbus::TransportState state = modbus::TransportState::IO;
    uint8_t exception = 0;
    uint32_t generation = 0;
  };
  struct Endpoint {
    std::string host = "0.0.0.0";
    uint16_t port = 502;
    uint8_t unit = 1;
    binary_sensor::BinarySensor *connected = nullptr;
    text_sensor::TextSensor *diagnostic = nullptr;
    std::array<sensor::Sensor *, 6> values{};
    QueueHandle_t requests = nullptr;
    QueueHandle_t snapshots = nullptr;
    TaskHandle_t task = nullptr;
  };
  struct Worker { Gateway *owner = nullptr; unsigned index = 0; };
  static void worker_entry_(void *argument);
  void worker_(unsigned index);
  void publish_(unsigned index, const Snapshot &snapshot);
  void invalidate_(unsigned index, const char *reason);
  std::array<Endpoint, 2> endpoints_{};
  std::array<Worker, 2> workers_{};
  std::atomic<bool> wifi_ready_{false};
  std::atomic<uint32_t> generation_{0};
};
}  // namespace esphome::alphaess_gateway
