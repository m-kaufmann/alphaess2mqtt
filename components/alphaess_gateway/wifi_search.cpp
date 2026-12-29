#include "alphaess_gateway.h"
#include "gateway_json.h"
#include "esp_wifi.h"
#include <algorithm>

namespace esphome::alphaess_gateway {
void Gateway::on_wifi_scan_results(const wifi::wifi_scan_vector_t<wifi::WiFiScanResult> &results) {
  xSemaphoreTake(web_mutex_,portMAX_DELAY);
  if (!scan_busy_) { xSemaphoreGive(web_mutex_); return; }
  scan_networks_.clear();
  for(const auto &entry:results) {
    const std::string ssid=entry.get_ssid().c_str();
    if(entry.get_is_hidden() || ssid.empty() || !web::clean_text(ssid,32)) continue;
    auto found=std::find_if(scan_networks_.begin(),scan_networks_.end(),[&](const ScanNetwork &n){return n.ssid==ssid;});
    if(found!=scan_networks_.end()) { found->rssi=std::max(found->rssi,int(entry.get_rssi())); found->secured|=entry.get_with_auth(); }
    else if(scan_networks_.size()<32) scan_networks_.push_back({ssid,entry.get_rssi(),entry.get_with_auth()});
  }
  std::sort(scan_networks_.begin(),scan_networks_.end(),[](const ScanNetwork &a,const ScanNetwork &b){return a.rssi>b.rssi;});
  scan_busy_=false; scan_error_.clear();
  xSemaphoreGive(web_mutex_);
}
void Gateway::scan_tick_() {
  if(scan_requested_.exchange(false)) {
    wifi_scan_config_t request{};
    request.show_hidden=false; request.scan_type=WIFI_SCAN_TYPE_ACTIVE;
    request.scan_time.active.min=30; request.scan_time.active.max=60;
    const auto result=esp_wifi_scan_start(&request,false);
    if(result!=ESP_OK) {
      xSemaphoreTake(web_mutex_,portMAX_DELAY); scan_busy_=false; scan_error_="WLAN-Suche derzeit nicht moeglich; bitte erneut versuchen"; xSemaphoreGive(web_mutex_);
    }
  }
  xSemaphoreTake(web_mutex_,portMAX_DELAY);
  if(scan_busy_ && uint32_t(millis()-scan_started_)>20000U) { scan_busy_=false; scan_error_="WLAN-Suche ohne Ergebnis; bitte erneut versuchen"; }
  xSemaphoreGive(web_mutex_);
}
std::string Gateway::scan_json_() {
  xSemaphoreTake(web_mutex_,portMAX_DELAY);
  auto body=web::build_json([&](JsonObject r) {
    r["scanning"]=scan_busy_; r["error"]=scan_error_;
    auto networks=r["networks"].to<JsonArray>();
    for(const auto &network:scan_networks_) {
      auto n=networks.add<JsonObject>(); n["ssid"]=network.ssid; n["rssi"]=network.rssi; n["secured"]=network.secured;
    }
  });
  xSemaphoreGive(web_mutex_); return body;
}
}  // namespace esphome::alphaess_gateway
