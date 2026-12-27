#include "alphaess_gateway.h"
#include "acthor_json.h"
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
  if (proxy_config_.enabled) {
    proxy_snapshots_=xQueueCreate(1,sizeof(proxy::Stats));
    if (!proxy_snapshots_) { mark_failed(); return; }
  }
  for (unsigned i = 0; i < endpoints_.size(); ++i) {
    auto &endpoint = endpoints_[i];
    if (endpoint.host == "0.0.0.0") { invalidate_(i, "Nicht eingerichtet"); continue; }
    endpoint.requests = xQueueCreate(1, sizeof(uint32_t));
    endpoint.snapshots = xQueueCreate(1, sizeof(Snapshot));
    workers_[i] = {this, i};
    if (!endpoint.requests || !endpoint.snapshots ||
        xTaskCreate(worker_entry_, i == 0 ? "alpha_read" : "acthor_read", i==0 && proxy_config_.enabled ? 12288 : 6144,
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
  proxy::Stats proxy_snapshot;
  if (proxy_snapshots_ && xQueueReceive(proxy_snapshots_,&proxy_snapshot,0)==pdTRUE) {
    xSemaphoreTake(web_mutex_,portMAX_DELAY); proxy_stats_=proxy_snapshot; xSemaphoreGive(web_mutex_);
  }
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
  if (index==0 && proxy_config_.enabled) { alpha_proxy_(); return; }
  auto &endpoint = endpoints_[index];
  uint16_t transaction = 0;
  unsigned cursor=0;
  for (;;) {
    uint32_t generation;
    if (xQueueReceive(endpoint.requests, &generation, portMAX_DELAY) != pdTRUE) continue;
    if (!wifi_ready_.load() || paused_.load() || restart_requested_.load() || generation != generation_.load()) continue;
    Snapshot snapshot;
    snapshot.generation = generation;
    const uint64_t deadline = modbus::monotonic_ms() + 3000U;
    if (index==0) {
      for (unsigned n=0;n<telemetry::GROUPS.size();++n) {
        if (!wifi_ready_.load() || paused_.load() || restart_requested_.load() || generation!=generation_.load() || modbus::monotonic_ms()>=deadline) break;
        const auto group=telemetry::GROUPS[cursor];
        cursor=(cursor+1)%telemetry::GROUPS.size();
        snapshot.attempted|=telemetry::fields(group);
        if(!group.optional) snapshot.required|=telemetry::fields(group);
        const auto result=modbus::read_holding(endpoint.host.c_str(),endpoint.port,
            {++transaction,endpoint.unit,group.address,group.quantity},std::min(deadline,modbus::monotonic_ms()+1000U));
        if (result.state==modbus::TransportState::OK) snapshot.valid|=telemetry::decode(group,result.words.data(),snapshot.values);
        else if(!group.optional) { snapshot.state=result.state; snapshot.exception=result.exception; }
      }
      if ((snapshot.valid&snapshot.required)==snapshot.required && snapshot.required) snapshot.state=modbus::TransportState::OK;
    } else if (acthor_http_) {
      snapshot.attempted=0x3f;
      auto response=acthor::read_http(endpoint.host.c_str(),endpoint.port,deadline);
      snapshot.state=response.state; snapshot.http_status=response.status;
      if (response.state==modbus::TransportState::OK) {
        const auto decoded=acthor::decode_http(response.body);
        snapshot.valid=decoded.valid;
        for (unsigned n=0;n<6;++n) snapshot.values[n]=decoded.values[n];
        if (!decoded.identity) snapshot.detail="HTTP: ungueltiges JSON oder kein unterstuetzter AC-THOR 9s";
        else if (!decoded.valid) snapshot.detail="HTTP: keine gueltigen Messwerte";
      } else snapshot.detail=response.state==modbus::TransportState::TIMEOUT ? "HTTP: Zeitbudget ueberschritten" :
          response.state==modbus::TransportState::CONNECT ? "HTTP: Verbindung fehlgeschlagen" : "HTTP: Antwortstatus oder Datenrahmen ungueltig";
    } else {
      const std::array<uint16_t,3> addresses{1002,1057,1082}, quantities{1,2,3};
      unsigned position=0;
      for (unsigned group=0;group<3;++group) {
        if (!wifi_ready_.load() || paused_.load() || restart_requested_.load() || generation!=generation_.load()) break;
        const auto result=modbus::read_holding(endpoint.host.c_str(),endpoint.port,
            {++transaction,endpoint.unit,addresses[group],quantities[group]},deadline);
        snapshot.state=result.state; snapshot.exception=result.exception;
        if (result.state!=modbus::TransportState::OK) break;
        for (unsigned n=0;n<quantities[group];++n) snapshot.values[position++]=result.words[n];
      }
      snapshot.attempted=0x3f;
      if (position==6 && snapshot.state==modbus::TransportState::OK && snapshot.values[3]<=11000 && snapshot.values[4]<=11000 && snapshot.values[5]<=11000)
        snapshot.valid=0x3f;
    }
    snapshot.duration_ms = uint32_t(modbus::monotonic_ms() - (deadline - 3000U));
    if (wifi_ready_.load() && !paused_.load() && !restart_requested_.load() && generation == generation_.load())
      xQueueOverwrite(endpoint.snapshots, &snapshot);
  }
}

void Gateway::invalidate_(unsigned index, const char *reason) {
  xSemaphoreTake(web_mutex_, portMAX_DELAY);
  views_[index].connected = false;
  views_[index].valid=0;
  views_[index].message = reason;
  xSemaphoreGive(web_mutex_);
  auto &endpoint = endpoints_[index];
  if (endpoint.connected) endpoint.connected->publish_state(false);
  if (endpoint.diagnostic) endpoint.diagnostic->publish_state(reason);
  for (auto *value : endpoint.values) if (value) value->publish_state(NAN);
}

bool Gateway::field_fresh_(const DeviceView &v, unsigned field, uint32_t now) const {
  return (v.valid&telemetry::bit(field)) && web_wifi_connected_ && !paused_.load() && !restart_requested_.load() &&
      uint32_t(now-v.observed[field])<=uint32_t(config_.poll_seconds)*2000U+3000U;
}

void Gateway::publish_(unsigned index, const Snapshot &snapshot) {
  xSemaphoreTake(web_mutex_,portMAX_DELAY);
  auto &v=views_[index];
  ++v.attempts; v.duration_ms=snapshot.duration_ms; v.exception=snapshot.exception; v.http_status=snapshot.http_status;
  v.valid&=~snapshot.attempted;
  const uint32_t now=millis();
  uint32_t accepted=snapshot.valid;
  for (unsigned n=0;n<(index==0 ? telemetry::COUNT : 6U);++n) {
    if (!(accepted&telemetry::bit(n))) continue;
    if (index==0 && telemetry::counter(n) && (v.known&telemetry::bit(n)) && snapshot.values[n]<v.values[n]) {
      accepted&=~telemetry::bit(n); continue;
    }
    v.values[n]=snapshot.values[n]; v.observed[n]=now; v.known|=telemetry::bit(n);
  }
  v.valid|=accepted;
  if (index==0) {
    uint32_t fresh=0;
    for (unsigned n=0;n<telemetry::PV_DC;++n) if (field_fresh_(v,n,now)) fresh|=telemetry::bit(n);
    if(field_fresh_(v,telemetry::PV4,now)) fresh|=telemetry::bit(telemetry::PV4);
    for(unsigned n=telemetry::PV_DC;n<telemetry::COUNT;++n) if(n!=telemetry::PV4) v.valid&=~telemetry::bit(n);
    const uint32_t derived=telemetry::derive(v.values,fresh,config_.pv_meter_mode,bool(v.known&telemetry::bit(telemetry::PV4)))&~fresh;
    v.valid|=derived; v.known|=derived;
    for (unsigned n=telemetry::PV_DC;n<telemetry::COUNT;++n) if (derived&telemetry::bit(n)) {
      uint32_t age=0;
      const uint32_t inputs=telemetry::derived_inputs(n,config_.pv_meter_mode,bool(fresh&telemetry::bit(telemetry::PV4)));
      for(unsigned input=0;input<telemetry::COUNT;++input)
        if(inputs&telemetry::bit(input)) age=std::max(age,uint32_t(now-v.observed[input]));
      v.observed[n]=now-age;
    }
  }
  v.connected=accepted!=0;
  if (accepted) { v.have_values=true; v.last_ok_ms=now; }
  const uint32_t required=snapshot.required ? snapshot.required : snapshot.attempted;
  const bool all=required && (accepted&required)==required;
  if (all) ++v.successes; else ++v.failures;
  v.message=all ? "Lesezyklus erfolgreich" : accepted ? "Teilweise gueltig; einzelne Messwerte fehlen" : snapshot.detail ? snapshot.detail : "Keine gueltigen Register im Lesezyklus";
  const auto values=v.values;
  uint32_t valid=0;
  for (unsigned n=0;n<(index==0 ? telemetry::COUNT : 6U);++n)
    if (field_fresh_(v,n,now)) valid|=telemetry::bit(n);
  xSemaphoreGive(web_mutex_);
  auto &endpoint=endpoints_[index];
  if (endpoint.connected) endpoint.connected->publish_state(v.connected);
  if (endpoint.diagnostic) endpoint.diagnostic->publish_state(v.message);
  for (unsigned n=0;n<(index==0 ? telemetry::COUNT : 6U);++n)
    if (endpoint.values[n]) endpoint.values[n]->publish_state(valid&telemetry::bit(n) ? values[n] : NAN);
}

void Gateway::dump_config() {
  ESP_LOGCONFIG(TAG, "AlphaESS2MQTT: FC03 / AC-THOR HTTP GET, separate read workers, no device writes");
  ESP_LOGCONFIG(TAG, "External proxy supported through independent IPv4 endpoints");
}
}  // namespace esphome::alphaess_gateway
