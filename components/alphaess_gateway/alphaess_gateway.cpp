#include "alphaess_gateway.h"
#include <cmath>
#include "esphome/components/wifi/wifi_component.h"
#include "esphome/core/log.h"

namespace esphome::alphaess_gateway {
static const char *const TAG = "alphaess_gateway";

void Gateway::set_endpoint(unsigned i, const std::string &host, uint16_t port, uint8_t unit) {
  endpoints_[i].host = host;
  endpoints_[i].port = port;
  endpoints_[i].unit = unit;
}

void Gateway::setup() {
  init_web_();
  if (is_failed()) return;
  firmware_setup_();
  for (unsigned i = 0; i < endpoints_.size(); ++i) {
    auto &endpoint = endpoints_[i];
    if (endpoint.host == "0.0.0.0") { invalidate_(i, "Nicht eingerichtet"); continue; }
    endpoint.requests = xQueueCreate(1, sizeof(uint32_t));
    endpoint.snapshots = xQueueCreate(1, sizeof(Snapshot));
    workers_[i] = {this, i};
    if (!endpoint.requests || !endpoint.snapshots ||
        xTaskCreate(worker_entry_, i == 0 ? "alpha_read" : "acthor_read", 6144,
                    &workers_[i], 1, &endpoint.task) != pdPASS) {
      if (endpoint.requests) { vQueueDelete(endpoint.requests); endpoint.requests = nullptr; }
      if (endpoint.snapshots) { vQueueDelete(endpoint.snapshots); endpoint.snapshots = nullptr; }
      invalidate_(i, "Lesedienst konnte nicht starten");
      status_set_error();
    } else invalidate_(i, "Warte auf WLAN");
  }
}

void Gateway::loop() {
  web_tick_();
  const bool ready = wifi::global_wifi_component != nullptr && wifi::global_wifi_component->is_connected();
  const bool previous = wifi_ready_.exchange(ready);
  if (previous != ready) {
    generation_.fetch_add(1);
    if (!ready) {
      for (unsigned i = 0; i < endpoints_.size(); ++i)
        if (endpoints_[i].task) invalidate_(i, "WLAN nicht verbunden");
    } else update();
  }
  for (unsigned i = 0; i < endpoints_.size(); ++i) {
    Snapshot snapshot;
    if (endpoints_[i].snapshots && xQueueReceive(endpoints_[i].snapshots, &snapshot, 0) == pdTRUE &&
        ready && snapshot.generation == generation_.load()) publish_(i, snapshot);
  }
}

void Gateway::update() {
  if (!wifi_ready_.load() || paused_.load() || restart_requested_.load()) return;
  const uint32_t generation = generation_.load();
  for (auto &endpoint : endpoints_)
    if (endpoint.requests) xQueueOverwrite(endpoint.requests, &generation);
}

void Gateway::worker_entry_(void *argument) {
  auto *worker = static_cast<Worker *>(argument);
  worker->owner->worker_(worker->index);
}

void Gateway::worker_(unsigned index) {
  auto &endpoint = endpoints_[index];
  uint16_t transaction = 0;
  for (;;) {
    uint32_t generation;
    if (xQueueReceive(endpoint.requests, &generation, portMAX_DELAY) != pdTRUE) continue;
    if (!wifi_ready_.load() || paused_.load() || restart_requested_.load() || generation != generation_.load()) continue;
    Snapshot snapshot;
    snapshot.generation = generation;
    const uint64_t deadline = modbus::monotonic_ms() + 3000U;
    const std::array<uint16_t, 3> addresses{1002, 1057, 1082};
    const std::array<uint16_t, 3> quantities{1, 2, 3};
    const unsigned groups = index == 0 ? 1 : 3;
    unsigned position = 0;
    for (unsigned group = 0; group < groups; ++group) {
      if (!wifi_ready_.load() || paused_.load() || restart_requested_.load() || generation != generation_.load()) break;
      const uint16_t address = index == 0 ? 0x0022 : addresses[group];
      const uint16_t quantity = index == 0 ? 1 : quantities[group];
      const auto result = modbus::read_holding(endpoint.host.c_str(), endpoint.port,
          {++transaction, endpoint.unit, address, quantity}, deadline);
      snapshot.state = result.state;
      snapshot.exception = result.exception;
      if (result.state != modbus::TransportState::OK) break;
      for (unsigned n = 0; n < quantity; ++n) snapshot.values[position++] = result.words[n];
    }
    snapshot.duration_ms = uint32_t(modbus::monotonic_ms() - (deadline - 3000U));
    if (wifi_ready_.load() && !paused_.load() && !restart_requested_.load() && generation == generation_.load())
      xQueueOverwrite(endpoint.snapshots, &snapshot);
  }
}

void Gateway::invalidate_(unsigned index, const char *reason) {
  xSemaphoreTake(web_mutex_, portMAX_DELAY);
  views_[index].connected = false;
  views_[index].message = reason;
  xSemaphoreGive(web_mutex_);
  auto &endpoint = endpoints_[index];
  if (endpoint.connected) endpoint.connected->publish_state(false);
  if (endpoint.diagnostic) endpoint.diagnostic->publish_state(reason);
  for (auto *value : endpoint.values) if (value) value->publish_state(NAN);
}

void Gateway::publish_(unsigned index, const Snapshot &snapshot) {
  xSemaphoreTake(web_mutex_, portMAX_DELAY);
  auto &view = views_[index];
  ++view.attempts;
  view.duration_ms = snapshot.duration_ms;
  view.exception = snapshot.exception;
  if (snapshot.state == modbus::TransportState::OK) {
    ++view.successes; view.last_ok_ms = millis();
    view.values = snapshot.values; view.have_values = true; view.connected = true;
    view.message = "Lesezyklus erfolgreich";
  } else ++view.failures;
  xSemaphoreGive(web_mutex_);
  if (snapshot.state != modbus::TransportState::OK) {
    const char *reason = "Transportfehler";
    switch (snapshot.state) {
      case modbus::TransportState::TIMEOUT: reason = "Zeitbudget ueberschritten"; break;
      case modbus::TransportState::FRAME: reason = "Ungueltige Modbus-Antwort"; break;
      case modbus::TransportState::CONNECT: reason = "Verbindung fehlgeschlagen"; break;
      case modbus::TransportState::EXCEPTION: reason = "Modbus-Exception"; break;
      case modbus::TransportState::DISABLED: reason = "Nicht eingerichtet"; break;
      default: break;
    }
    invalidate_(index, reason);
    return;
  }
  auto &endpoint = endpoints_[index];
  if (endpoint.connected) endpoint.connected->publish_state(true);
  if (endpoint.diagnostic) endpoint.diagnostic->publish_state("Lesezyklus erfolgreich");
  const unsigned count = index == 0 ? 1 : 6;
  for (unsigned n = 0; n < count; ++n)
    if (endpoint.values[n]) endpoint.values[n]->publish_state(snapshot.values[n]);
}

void Gateway::dump_config() {
  ESP_LOGCONFIG(TAG, "AlphaESS2MQTT: FC03-only, separate read workers, no device writes");
  ESP_LOGCONFIG(TAG, "External proxy supported through independent IPv4 endpoints");
}
}  // namespace esphome::alphaess_gateway
