#include "alphaess_gateway.h"
#include "gateway_json.h"
#include "mqtt_output.h"
#include "esp_crt_bundle.h"
#include "esp_timer.h"
#include "esphome/core/helpers.h"
#include "nvs.h"
#include <ctime>

namespace esphome::alphaess_gateway {
void Gateway::mqtt_event_(void *argument, esp_event_base_t, int32_t event, void *) {
  auto *self=static_cast<Gateway *>(argument);
  if (event==MQTT_EVENT_CONNECTED) { self->mqtt_connected_=true; ++self->mqtt_connections_; }
  if (event==MQTT_EVENT_DISCONNECTED) { self->mqtt_connected_=false; self->mqtt_rebuild_=true; }
  if (event==MQTT_EVENT_ERROR) ++self->mqtt_errors_;
  // No subscriptions, command parsing or device writes.
}

void Gateway::energy_tick_() {
  const uint32_t now=millis();
  if (energy_tick_at_ && uint32_t(now-energy_tick_at_)<1000U) return;
  energy_tick_at_=now;
  xSemaphoreTake(web_mutex_,portMAX_DELAY);
  if (!energy_restored_) {
    alpha_energy_signature_=telemetry::energy_source_signature(config_.endpoints[0].host+":"+
        std::to_string(config_.endpoints[0].port)+":"+std::to_string(config_.endpoints[0].unit)+":"+std::to_string(config_.pv_meter_mode));
    nvs_handle_t handle;
    if (nvs_open("alphaess2mqtt",NVS_READONLY,&handle)==ESP_OK) {
      telemetry::EnergyDisk saved; size_t size=sizeof(saved);
      if (nvs_get_blob(handle,"energy_v1",&saved,&size)==ESP_OK && size==sizeof(saved) && saved.magic==0x41453231)
        day_energy_.restore(saved.day,saved.boiler,saved.puffer);
      telemetry::SupplyEnergyDisk portions; size=sizeof(portions);
      if(nvs_get_blob(handle,"supply_v1",&portions,&size)==ESP_OK && size==sizeof(portions)) supply_energy_.restore(portions);
      telemetry::AlphaEnergyDisk alpha_saved; size=sizeof(alpha_saved);
      for(const char *key:{"alpha_day_v2","alpha_day_v1"}) {
        size=sizeof(alpha_saved);
        if(nvs_get_blob(handle,key,&alpha_saved,&size)==ESP_OK && size==sizeof(alpha_saved) &&
            alpha_day_energy_.restore(alpha_saved,alpha_energy_signature_)) break;
      }
      nvs_close(handle);
    }
    energy_restored_=true;
  }
  const auto wall=std::time(nullptr);
  std::tm local{};
  const bool time_valid=wall>=1700000000 && localtime_r(&wall,&local);
  const uint32_t date=time_valid ? (local.tm_year+1900)*10000+(local.tm_mon+1)*100+local.tm_mday : 0;
  const auto &v=views_[1];
  const bool valid=field_fresh_(v,1,now) && field_fresh_(v,3,now);
  day_energy_.observe(uint64_t(esp_timer_get_time()/1000),wall,date,
      time_valid?local.tm_hour*3600+local.tm_min*60+local.tm_sec:0,
      v.values[3],int(v.values[1]),config_.mqtt.boiler_relay,valid,uint32_t(config_.poll_seconds)*2000U+3000U);
  for(unsigned n=0;n<2;++n) {
    auto &part=n==0 ? supply_energy_.solar : supply_energy_.grid;
    const unsigned field=n==0 ? 4 : 5;
    part.observe(uint64_t(esp_timer_get_time()/1000),wall,date,
        time_valid?local.tm_hour*3600+local.tm_min*60+local.tm_sec:0,
        v.values[field],int(v.values[1]),config_.mqtt.boiler_relay,
        valid && field_fresh_(v,field,now),uint32_t(config_.poll_seconds)*2000U+3000U);
  }
  auto &alpha=views_[0];
  std::array<double,5> input{}; uint32_t fresh=0;
  for(unsigned n=0;n<5;++n) {
    const unsigned source=telemetry::DAY_INPUTS[n]; input[n]=alpha.values[source];
    if(field_fresh_(alpha,source,now)) fresh|=1U<<n;
  }
  alpha_day_energy_.observe(uint64_t(esp_timer_get_time()/1000),wall,date,
      time_valid?local.tm_hour*3600+local.tm_min*60+local.tm_sec:0,input,fresh,uint32_t(config_.poll_seconds)*2000U+3000U);
  for(unsigned n=0;n<6;++n) {
    const unsigned field=telemetry::DAY_FIELDS[n]; const uint32_t bit=telemetry::bit(field);
    alpha.valid&=~bit;
    if(date && alpha_day_energy_.day==date && (alpha_day_energy_.known&(1U<<n))) {
      alpha.values[field]=alpha_day_energy_.values[n]; alpha.known|=bit;
      const bool current=n<5 ? bool(fresh&(1U<<n)) : (fresh&31U)==31U;
      if(current) {
        uint32_t age=0;
        for(unsigned input_index=0;input_index<5;++input_index)
          if(n==5 || n==input_index) age=std::max(age,uint32_t(now-alpha.observed[telemetry::DAY_INPUTS[input_index]]));
        alpha.valid|=bit; alpha.observed[field]=now-age;
      }
    } else alpha.known&=~bit;
  }
  if (date && uint32_t(now-energy_saved_at_)>=300000U) {
    telemetry::EnergyDisk saved; saved.day=day_energy_.day; saved.boiler=day_energy_.boiler; saved.puffer=day_energy_.puffer;
    nvs_handle_t handle;
    bool ok=false;
    if (nvs_open("alphaess2mqtt",NVS_READWRITE,&handle)==ESP_OK) {
      ok=nvs_set_blob(handle,"energy_v1",&saved,sizeof(saved))==ESP_OK;
      if(supply_energy_.solar.day) {
        const auto portions=supply_energy_.checkpoint();
        ok=nvs_set_blob(handle,"supply_v1",&portions,sizeof(portions))==ESP_OK && ok;
      }
      if(alpha_day_energy_.day && alpha_day_energy_.known) {
        const auto alpha_saved=alpha_day_energy_.checkpoint(alpha_energy_signature_);
        ok=nvs_set_blob(handle,"alpha_day_v2",&alpha_saved,sizeof(alpha_saved))==ESP_OK && ok;
      }
      ok=nvs_commit(handle)==ESP_OK && ok;
      nvs_close(handle);
    }
    energy_save_failed_=!ok; energy_saved_at_=now;
  }
  xSemaphoreGive(web_mutex_);
}

void Gateway::mqtt_tick_() {
  energy_tick_();
  const uint32_t now=millis();
  const auto &m=mqtt_config_;  // Boot copy: unchanged while the client owns its pointers.
  if (!m.enabled) return;
  if (mqtt_rebuild_.exchange(false) || (!wifi_ready_.load() && mqtt_client_)) {
    if (mqtt_client_) { esp_mqtt_client_stop(mqtt_client_); esp_mqtt_client_destroy(mqtt_client_); mqtt_client_=nullptr; }
    mqtt_connected_=false; mqtt_rebuild_=false; mqtt_next_start_=now+10000;
  }
  if (!wifi_ready_.load() || restart_requested_.load()) return;
  if (!mqtt_client_) {
    if ((mqtt_next_start_ && int32_t(now-mqtt_next_start_)<0) || (m.tls && std::time(nullptr)<1700000000)) return;
    mqtt_id_="alphaess2mqtt-"+get_mac_address(); mqtt_will_topic_=m.status_base+"/availability";
    esp_mqtt_client_config_t options{};
    options.broker.address.hostname=m.host.c_str(); options.broker.address.port=m.port;
    options.broker.address.transport=m.tls ? MQTT_TRANSPORT_OVER_SSL : MQTT_TRANSPORT_OVER_TCP;
    if (m.tls) options.broker.verification.crt_bundle_attach=esp_crt_bundle_attach;
    options.credentials.client_id=mqtt_id_.c_str();
    if (!m.username.empty()) options.credentials.username=m.username.c_str();
    if (!m.password.empty()) options.credentials.authentication.password=m.password.c_str();
    options.session.keepalive=30; options.session.protocol_ver=MQTT_PROTOCOL_V_3_1_1;
    options.session.last_will.topic=mqtt_will_topic_.c_str(); options.session.last_will.msg="offline";
    options.session.last_will.msg_len=7; options.session.last_will.qos=1; options.session.last_will.retain=true;
    options.network.timeout_ms=1500; options.network.disable_auto_reconnect=true;
    options.buffer.size=2048; options.task.stack_size=6144; options.outbox.limit=8192;
    mqtt_client_=esp_mqtt_client_init(&options);
    if (!mqtt_client_ || esp_mqtt_client_register_event(mqtt_client_,MQTT_EVENT_ANY,mqtt_event_,this)!=ESP_OK || esp_mqtt_client_start(mqtt_client_)!=ESP_OK) {
      if (mqtt_client_) { esp_mqtt_client_destroy(mqtt_client_); mqtt_client_=nullptr; }
      ++mqtt_errors_; mqtt_next_start_=now+10000;
    }
    return;
  }
  if (!mqtt_connected_.load()) return;
  const auto connection=mqtt_connections_.load();
  const bool initial=connection!=mqtt_seen_connection_;
  if (!initial && uint32_t(now-mqtt_last_publish_)<uint32_t(m.interval)*1000U) return;
  mqtt_seen_connection_=connection; mqtt_last_publish_=now;
  xSemaphoreTake(web_mutex_,portMAX_DELAY);
  uint32_t alpha_valid=0;
  for (unsigned n=0;n<telemetry::COUNT;++n) if (field_fresh_(views_[0],n,now)) alpha_valid|=telemetry::bit(n);
  const bool acthor_valid=field_fresh_(views_[1],1,now) && field_fresh_(views_[1],3,now);
  const auto wall=std::time(nullptr); std::tm local{}; char stamp[32]{};
  if (wall>=1700000000 && localtime_r(&wall,&local)) std::strftime(stamp,sizeof(stamp),"%Y-%m-%d %H:%M:%S",&local);
  uint32_t acthor_fields=0;
  for(unsigned n=0;n<6;++n) if(field_fresh_(views_[1],n,now)) acthor_fields|=telemetry::bit(n);
  const uint32_t alpha_date=stamp[0] ? uint32_t((local.tm_year+1900)*10000+(local.tm_mon+1)*100+local.tm_mday) : 0;
  if(!alpha_date || alpha_day_energy_.day!=alpha_date)
    for(unsigned n=telemetry::PV_TODAY;n<telemetry::COUNT;++n) alpha_valid&=~telemetry::bit(n);
  auto output=telemetry::messages(m,views_[0].values,alpha_valid,views_[1].values,acthor_valid,day_energy_,stamp,acthor_fields,alpha_day_energy_.day,&supply_energy_);
  const auto quality=web::build_json([&](JsonObject r) {
    r["timestamp"]=stamp; r["acthor_valid"]=acthor_valid; r["day"]=day_energy_.day; r["day_complete"]=day_energy_.complete;
    r["boiler_energy_observed"]=day_energy_.boiler; r["puffer_energy_observed"]=day_energy_.puffer;
    r["energy_save_failed"]=energy_save_failed_;
    auto a=r["alphaess"].to<JsonObject>();
    for (unsigned n=0;n<telemetry::COUNT;++n) {
      auto q=a[telemetry::NAMES[n]].to<JsonObject>(); q["valid"]=bool(alpha_valid&telemetry::bit(n));
      if(n>=telemetry::PV_TODAY) {
        q["day_complete"]=bool(alpha_day_energy_.complete&(1U<<(n-telemetry::PV_TODAY)));
        q["day"]=alpha_day_energy_.day;
        q["method"]=n==telemetry::HOUSE_TODAY ? "counter_balance" : "counter_delta";
      }
      if (views_[0].known&telemetry::bit(n)) q["age"]=uint32_t(now-views_[0].observed[n])/1000; else q["age"]=nullptr;
    }
  });
  xSemaphoreGive(web_mutex_);
  if (!quality.empty()) output.push_back({m.status_base+"/quality",quality});
  unsigned queued=0,dropped=0;
  if (initial) {
    if (esp_mqtt_client_enqueue(mqtt_client_,mqtt_will_topic_.c_str(),"online",6,0,true,true)<0) ++dropped; else ++queued;
  }
  for (const auto &message:output) {
    // Bounded asynchronous queue; destroyed on disconnect. Never replay a previous session.
    if (!mqtt_connected_.load() || esp_mqtt_client_enqueue(mqtt_client_,message.topic.c_str(),message.payload.c_str(),message.payload.size(),0,false,true)<0) ++dropped;
    else ++queued;
  }
  xSemaphoreTake(web_mutex_,portMAX_DELAY); mqtt_queued_+=queued; mqtt_dropped_+=dropped; xSemaphoreGive(web_mutex_);
}
}  // namespace esphome::alphaess_gateway
