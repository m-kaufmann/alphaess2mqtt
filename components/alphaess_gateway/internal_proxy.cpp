#include "alphaess_gateway.h"
#include <memory>

namespace esphome::alphaess_gateway {
void Gateway::alpha_proxy_() {
  auto &endpoint=endpoints_[0];
  std::unique_ptr<proxy::Server> server;
  proxy::Fairness fairness;
  Snapshot snapshot;
  uint32_t server_generation=0,server_ip=0,last_stats=0;
  uint64_t deadline=0;
  unsigned cursor=0,groups=0;
  bool pending=false;
  for (;;) {
    const uint32_t generation=generation_.load(),station_ip=proxy_station_ip_.load();
    auto gate=[&]() { return wifi_ready_.load() && !paused_.load() && !restart_requested_.load() && generation==generation_.load() && station_ip==proxy_station_ip_.load(); };
    if (!gate() || !station_ip) {
      server.reset(); pending=false;
      const proxy::Stats stopped{}; xQueueOverwrite(proxy_snapshots_,&stopped);
      vTaskDelay(pdMS_TO_TICKS(20)); continue;
    }
    if (!server || server_generation!=generation || server_ip!=station_ip) {
      proxy::Config c; c.host=endpoint.host; c.upstream_port=endpoint.port; c.unit=endpoint.unit;
      c.listen_port=proxy_config_.port; c.client_ip=proxy_config_.client_ip; c.bind_ip=station_ip;
      server=std::make_unique<proxy::Server>(c); server->set_self_ip(station_ip);
      server_generation=generation; server_ip=station_ip; pending=false;
    }
    uint32_t requested;
    if (!pending && xQueueReceive(endpoint.requests,&requested,0)==pdTRUE && requested==generation) {
      snapshot=Snapshot{}; snapshot.generation=generation; groups=0; pending=true;
      deadline=modbus::monotonic_ms()+3000U;
    }
    const bool external=server->step(gate);
    if (!gate()) { server.reset(); pending=false; continue; }
    if (pending && modbus::monotonic_ms()<deadline && fairness.internal_turn(external,pending)) {
      const auto group=telemetry::GROUPS[cursor]; cursor=(cursor+1)%telemetry::GROUPS.size();
      snapshot.attempted|=telemetry::fields(group);
      if(!group.optional) snapshot.required|=telemetry::fields(group);
      ++groups;
      const auto result=server->read_internal({0,endpoint.unit,group.address,group.quantity},
          std::min(deadline,modbus::monotonic_ms()+1000U),gate);
      if (result.state==modbus::TransportState::OK) snapshot.valid|=telemetry::decode(group,result.words.data(),snapshot.values);
      else if(!group.optional) { snapshot.state=result.state; snapshot.exception=result.exception; }
    }
    if (pending && (groups==telemetry::GROUPS.size() || modbus::monotonic_ms()>=deadline)) {
      if (snapshot.required && (snapshot.valid&snapshot.required)==snapshot.required) snapshot.state=modbus::TransportState::OK;
      snapshot.duration_ms=uint32_t(modbus::monotonic_ms()-(deadline-3000U));
      if (gate()) xQueueOverwrite(endpoint.snapshots,&snapshot);
      pending=false;
    }
    const uint32_t now=millis();
    if (uint32_t(now-last_stats)>=100) {
      const auto stats=server->stats(); xQueueOverwrite(proxy_snapshots_,&stats); last_stats=now;
    }
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}
}  // namespace esphome::alphaess_gateway
