#include "alphaess_gateway.h"
#include "gateway_json.h"
#include "route_config_json.h"
#include "gateway_page.h"
#include "gateway_icons.h"
#include "esphome/components/wifi/wifi_component.h"
#include "esphome/core/application.h"
#include "esphome/core/helpers.h"
#include "esp_random.h"
#include "esp_system.h"
#include "nvs.h"
#include <cstdio>
#include <ctime>
#include <memory>

namespace esphome::alphaess_gateway {
namespace {
template<size_t N> bool keys(JsonObject object, const std::array<const char *, N> &allowed) {
  for (JsonPair item : object) {
    bool found = false;
    for (const char *name : allowed) if (item.key() == name) found = true;
    if (!found) return false;
  }
  return true;
}
}

void Gateway::init_web_() {
  web_mutex_ = xSemaphoreCreateMutex();
  if (!web_mutex_) { mark_failed(); return; }
  for (unsigned i = 0; i < 2; ++i) {
    config_.endpoints[i].host = endpoints_[i].host;
    config_.endpoints[i].port = endpoints_[i].port;
    config_.endpoints[i].unit = endpoints_[i].unit;
  }
  nvs_handle_t handle;
  if (nvs_open("alphaess2mqtt", NVS_READONLY, &handle) == ESP_OK) {
    for (const char *key:{"config_v8","config_v7","config_v6","config_v5","config_v4","config_v3","config_v2","config_v1"}) {
      size_t size=0;
      if (nvs_get_blob(handle,key,nullptr,&size)!=ESP_OK) continue;
      if (!size || size>web::HttpRequestBody::MAX_BYTES) { boot_message_="Gespeicherte Einrichtung ungueltig; vorheriger Stand oder Grundprofil aktiv"; continue; }
      std::string body(size,'\0'),error;
      web::Config restored;
      if (nvs_get_blob(handle,key,body.data(),&size)==ESP_OK && decode_config_(body,config_,restored,error)) { config_=restored; break; }
      boot_message_="Gespeicherte Einrichtung ungueltig; vorheriger Stand oder Grundprofil aktiv";
    }
    nvs_close(handle);
  }
  for (unsigned i = 0; i < 2; ++i)
    set_endpoint(i, config_.endpoints[i].host, config_.endpoints[i].port, config_.endpoints[i].unit);
  set_update_interval(uint32_t(config_.poll_seconds) * 1000U);
  acthor_http_=config_.acthor_http;
  mqtt_config_=config_.mqtt;
  proxy_config_=config_.proxy;
  auto *wifi = wifi::global_wifi_component;
  wifi->add_scan_results_listener(this);
  auto ap = wifi->get_ap();
  ap.set_ssid("AlphaESS2MQTT-" + get_mac_address().substr(6));
  ap.set_password("");
  wifi->set_ap(ap);
  wifi->set_ap_timeout(60000);
  wifi->set_reboot_timeout(0);
  web_ap_ssid_ = ap.get_ssid().c_str();
  if (config_.wifi_configured) {
    wifi->clear_sta();
    wifi->init_sta(2);
    for (const auto &profile : config_.wifi) {
      if (profile.ssid.empty()) continue;
      wifi::WiFiAP station;
      station.set_ssid(profile.ssid);
      station.set_password(profile.password);
      wifi->add_sta(station);
    }
  }
  char token[33];
  std::snprintf(token, sizeof(token), "%08lx%08lx%08lx%08lx",
      static_cast<unsigned long>(esp_random()), static_cast<unsigned long>(esp_random()),
      static_cast<unsigned long>(esp_random()), static_cast<unsigned long>(esp_random()));
  csrf_ = token;
  web_server_base::global_web_server_base->add_handler(this);
}

void Gateway::web_tick_() {
  if (restart_requested_.load()) {
    if (!restart_at_) { restart_at_ = millis(); paused_ = true; generation_.fetch_add(1); }
    if (uint32_t(millis() - restart_at_) >= 1500U) App.safe_reboot();
  }
  auto *wifi = wifi::global_wifi_component;
  xSemaphoreTake(web_mutex_, portMAX_DELAY);
  web_wifi_connected_ = wifi->is_connected();
  web_ssid_ = web_wifi_connected_ ? std::string(wifi->get_sta().get_ssid().c_str()) : "";
  char address[network::IP_ADDRESS_BUFFER_SIZE];
  web_ip_ = web_wifi_connected_ ? wifi->get_ip_addresses()[0].str_to(address) : "";
  in_addr station_address{};
  if (web_wifi_connected_) ::inet_pton(AF_INET,web_ip_.c_str(),&station_address);
  proxy_station_ip_=station_address.s_addr;
  web_rssi_ = web_wifi_connected_ ? wifi->wifi_rssi() : 0;
  if (web_wifi_connected_ && !config_.wifi_configured && config_.wifi[0].ssid.empty()) {
    config_.wifi[0].ssid = wifi->get_sta().get_ssid().c_str();
    config_.wifi[0].password = wifi->get_sta().get_password().c_str();
  }
  xSemaphoreGive(web_mutex_);
  scan_tick_();
  firmware_tick_();
  mqtt_tick_();
}

std::string Gateway::config_json_(const web::Config &c, bool secrets) {
  return web::build_json([&](JsonObject r) {
    r["schema"] = 8; r["acthor_http"] = c.acthor_http; r["revision"] = c.revision; r["name"] = c.name;
    r["poll_seconds"] = c.poll_seconds; r["pv_meter_mode"]=c.pv_meter_mode; r["wifi_configured"] = c.wifi_configured;
    auto p=r["proxy"].to<JsonObject>(); p["enabled"]=c.proxy.enabled; p["port"]=c.proxy.port; p["client_ip"]=c.proxy.client_ip;
    auto m=r["mqtt"].to<JsonObject>();
    m["enabled"]=c.mqtt.enabled; m["host"]=c.mqtt.host; m["port"]=c.mqtt.port; m["tls"]=c.mqtt.tls;
    m["username"]=c.mqtt.username; m["password_set"]=!c.mqtt.password.empty(); m["interval"]=c.mqtt.interval;
    m["alpha_base"]=c.mqtt.alpha_base; m["acthor_base"]=c.mqtt.acthor_base; m["acthor_topic"]=c.mqtt.acthor_topic; m["status_base"]=c.mqtt.status_base;
    m["boiler_relay"]=c.mqtt.boiler_relay;
    auto routes=m["routes"].to<JsonArray>();
    for(unsigned n=0;n<web::ROUTE_COUNT;++n) {
      const auto route=web::effective_route(c.mqtt,n); auto row=routes.add<JsonObject>();
      row["id"]=web::route_id(n); row["enabled"]=route.enabled; row["topic"]=route.topic;
    }
    if (secrets) m["password"]=c.mqtt.password;
    auto networks = r["wifi"].to<JsonArray>();
    for (const auto &w : c.wifi) {
      auto row = networks.add<JsonObject>();
      row["ssid"] = w.ssid; row["password_set"] = !w.password.empty();
      row["open"] = !w.ssid.empty() && w.password.empty();
      if (secrets) row["password"] = w.password;
    }
    for (unsigned i = 0; i < 2; ++i) {
      auto e = r[i == 0 ? "alphaess" : "acthor"].to<JsonObject>();
      e["host"] = c.endpoints[i].host; e["port"] = c.endpoints[i].port;
      e["unit_id"] = c.endpoints[i].unit; e["via_proxy"] = c.endpoints[i].via_proxy;
    }
  });
}

bool Gateway::decode_config_(const std::string &body, const web::Config &old,
                            web::Config &out, std::string &error) {
  out = old;
  const bool parsed = json::parse_json(body, [&](JsonObject r) {
    if (!keys(r, std::array{"schema", "revision", "name", "poll_seconds", "wifi_configured", "wifi", "alphaess", "acthor", "mqtt", "pv_meter_mode", "proxy", "acthor_http"}) ||
        !r["schema"].is<unsigned>() || (r["schema"].as<unsigned>() < 1 || r["schema"].as<unsigned>() > 8) ||
        !r["revision"].is<uint32_t>() || !r["name"].is<const char *>() ||
        !r["poll_seconds"].is<uint16_t>() || !r["wifi_configured"].is<bool>() ||
        !r["wifi"].is<JsonArray>() || r["wifi"].size() != 2) return false;
    if (r["schema"].as<unsigned>()>=4 && !r["acthor_http"].is<bool>()) return false;
    out.acthor_http=r["schema"].as<unsigned>()>=4 ? r["acthor_http"].as<bool>() : false;
    if (!r["proxy"].isNull()) {
      if (!r["proxy"].is<JsonObject>()) return false;
      JsonObject p=r["proxy"];
      if (!keys(p,std::array{"enabled","port","client_ip"}) || !p["enabled"].is<bool>() || !p["port"].is<uint16_t>() || !p["client_ip"].is<const char *>()) return false;
      out.proxy.enabled=p["enabled"]; out.proxy.port=p["port"]; out.proxy.client_ip=p["client_ip"].as<std::string>();
    }
    if (!r["pv_meter_mode"].isNull()) {
      if (!r["pv_meter_mode"].is<uint8_t>()) return false;
      out.pv_meter_mode=r["pv_meter_mode"].as<uint8_t>();
    }
    if (!r["mqtt"].isNull()) {
      if (!r["mqtt"].is<JsonObject>()) return false;
      JsonObject m=r["mqtt"];
      if (!keys(m,std::array{"enabled","host","port","tls","username","password","password_set","clear_password","interval","alpha_base","acthor_base","acthor_topic","status_base","boiler_relay","routes"}) ||
          !m["enabled"].is<bool>() || !m["tls"].is<bool>() || !m["port"].is<uint16_t>() || !m["interval"].is<uint16_t>() || !m["boiler_relay"].is<uint8_t>()) return false;
      for (const char *key:{"host","username","alpha_base","acthor_topic","status_base"}) if (!m[key].is<const char *>()) return false;
      if ((!m["password"].isNull() && !m["password"].is<const char *>()) || (!m["clear_password"].isNull() && !m["clear_password"].is<bool>())) return false;
      auto &target=out.mqtt;
      if(r["schema"].as<unsigned>()>=6 && !m["acthor_base"].is<const char *>()) return false;
      target.acthor_base=r["schema"].as<unsigned>()>=6 ? web::normalize_base(m["acthor_base"].as<std::string>()) : std::string();
      target.routes_configured=r["schema"].as<unsigned>()>=5;
      if(target.routes_configured) {
        if(!web::read_routes(m["routes"],r["schema"].as<unsigned>(),target)) return false;
      }
      target.enabled=m["enabled"]; target.tls=m["tls"]; target.port=m["port"]; target.interval=m["interval"]; target.boiler_relay=m["boiler_relay"];
      target.host=m["host"].as<std::string>(); target.username=m["username"].as<std::string>();
      target.alpha_base=m["alpha_base"].as<std::string>();
      if(r["schema"].as<unsigned>()>=6) target.alpha_base=web::normalize_base(target.alpha_base);
      target.acthor_topic=m["acthor_topic"].as<std::string>(); target.status_base=m["status_base"].as<std::string>();
      const std::string password=m["password"].isNull()?std::string():m["password"].as<std::string>();
      const bool clear=m["clear_password"].as<bool>();
      if (!web::mqtt_password_update(old.mqtt,target,password,clear)) return false;
    }
    out.revision = r["revision"].as<uint32_t>();
    out.name = r["name"].as<std::string>(); out.poll_seconds = r["poll_seconds"].as<uint16_t>();
    out.wifi_configured = r["wifi_configured"].as<bool>();
    for (unsigned i = 0; i < 2; ++i) {
      if (!r["wifi"][i].is<JsonObject>()) return false;
      JsonObject w = r["wifi"][i];
      if (!keys(w, std::array{"ssid", "password", "password_set", "open"}) ||
          !w["ssid"].is<const char *>() || !w["open"].is<bool>() ||
          (!w["password"].isNull() && !w["password"].is<const char *>())) return false;
      const auto ssid = w["ssid"].as<std::string>();
      const auto password = w["password"].isNull() ? std::string() : w["password"].as<std::string>();
      const bool open = w["open"].as<bool>();
      if (!web::network_update(old.wifi[i], ssid, password, open, out.wifi[i])) return false;
    }
    for (unsigned i = 0; i < 2; ++i) {
      const char *key = i == 0 ? "alphaess" : "acthor";
      if (!r[key].is<JsonObject>()) return false;
      JsonObject e = r[key];
      if (!keys(e, std::array{"host", "port", "unit_id", "via_proxy"}) || !e["host"].is<const char *>() ||
          !e["port"].is<uint16_t>() || !e["unit_id"].is<uint8_t>() || !e["via_proxy"].is<bool>()) return false;
      out.endpoints[i] = {e["host"].as<std::string>(), e["port"].as<uint16_t>(),
                          e["unit_id"].as<uint8_t>(), e["via_proxy"].as<bool>()};
    }
    return true;
  });
  if (!parsed) error = "Einrichtung unvollstaendig oder Passwort fuer neues WLAN fehlt";
  else error = web::validate(out);
  if (error.empty() && out.wifi_configured != (!out.wifi[0].ssid.empty() || !out.wifi[1].ssid.empty()))
    error = "WLAN-Einrichtung widerspruechlich";
  return error.empty();
}

bool Gateway::save_config_(const web::Config &config) {
  const auto body = config_json_(config, true);
  if (body.empty() || body.size() > web::HttpRequestBody::MAX_BYTES) return false;
  nvs_handle_t handle;
  if (nvs_open("alphaess2mqtt", NVS_READWRITE, &handle) != ESP_OK) return false;
  const bool saved = nvs_set_blob(handle, "config_v8", body.data(), body.size()) == ESP_OK && nvs_commit(handle) == ESP_OK;
  nvs_close(handle);
  return saved;
}

std::string Gateway::status_json_() {
  xSemaphoreTake(web_mutex_, portMAX_DELAY);
  const uint32_t now = millis();
  const auto wall=std::time(nullptr); std::tm local{};
  const uint32_t alpha_date=wall>=1700000000 && localtime_r(&wall,&local) ?
      uint32_t((local.tm_year+1900)*10000+(local.tm_mon+1)*100+local.tm_mday) : 0;
  const auto result = web::build_json([&](JsonObject r) {
    r["name"] = config_.name; r["revision"] = config_.revision; r["csrf"] = csrf_;
    r["device_id"] = get_mac_address(); r["uptime_seconds"] = now / 1000;
    r["restarting"] = restart_requested_.load(); r["paused"] = paused_.load();
    r["boot_message"] = boot_message_; r["poll_seconds"] = config_.poll_seconds;
    r["wifi_connected"] = web_wifi_connected_; r["wifi_ssid"] = web_ssid_;
    r["ip"] = web_ip_; r["rssi"] = web_rssi_; r["ap_ssid"] = web_ap_ssid_;
    r["heap_free"] = esp_get_free_heap_size(); r["heap_minimum"] = esp_get_minimum_free_heap_size();
    auto features = r["features"].to<JsonObject>();
    features["mqtt"] = true; features["internal_proxy"] = true;
    auto proxy=r["proxy"].to<JsonObject>();
    const bool running=config_.proxy.enabled && web_wifi_connected_ && !paused_.load() && !restart_requested_.load() && proxy_stats_.listening;
    proxy["enabled"]=config_.proxy.enabled; proxy["listening"]=running;
    proxy["ip"]=web_ip_; proxy["port"]=config_.proxy.port; proxy["client_ip"]=config_.proxy.client_ip;
    proxy["clients"]=running ? proxy_stats_.clients : 0;
    proxy["accepted"]=proxy_stats_.accepted; proxy["rejected"]=proxy_stats_.rejected;
    proxy["requests"]=proxy_stats_.requests; proxy["forwarded"]=proxy_stats_.forwarded;
    proxy["blocked"]=proxy_stats_.blocked; proxy["errors"]=proxy_stats_.errors; proxy["timeouts"]=proxy_stats_.timeouts;
    proxy["upstream_connections"]=proxy_stats_.upstream_connections; proxy["duration_ms"]=proxy_stats_.last_duration_ms;
    proxy["message"]=!config_.proxy.enabled ? "Deaktiviert; direkter oder externer Zugriff" : running ? "Bereit; FC03, maximal zwei AC-THOR-Verbindungen" : "Proxy nicht bereit; WLAN, Upstream und Diagnose pruefen";
    auto mqtt=r["mqtt"].to<JsonObject>();
    mqtt["enabled"]=config_.mqtt.enabled; mqtt["connected"]=mqtt_connected_.load(); mqtt["connections"]=mqtt_connections_.load();
    mqtt["errors"]=mqtt_errors_.load(); mqtt["queued"]=mqtt_queued_; mqtt["dropped"]=mqtt_dropped_;
    mqtt["message"]=!config_.mqtt.enabled?"Deaktiviert":mqtt_connected_.load()?"Verbunden; nur Ausgabe":"Warte auf Broker/WLAN/Uhrzeit";
    auto energy=r["acthor_energy"].to<JsonObject>(); energy["day"]=day_energy_.day; energy["complete"]=day_energy_.complete;
    energy["boiler"]=day_energy_.boiler; energy["puffer"]=day_energy_.puffer; energy["save_failed"]=energy_save_failed_;
    energy["known"]=day_energy_.known;
    for(unsigned n=0;n<2;++n) {
      const auto &part=n==0 ? supply_energy_.solar : supply_energy_.grid;
      auto e=energy[n==0 ? "solar" : "grid"].to<JsonObject>();
      e["day"]=part.day; e["known"]=part.known; e["complete"]=part.complete;
      e["boiler"]=part.boiler; e["puffer"]=part.puffer;
    }
    auto alpha_energy=r["alphaess_energy"].to<JsonObject>();
    alpha_energy["day"]=alpha_day_energy_.day; alpha_energy["known"]=alpha_day_energy_.known;
    alpha_energy["complete_mask"]=alpha_day_energy_.complete; alpha_energy["save_failed"]=energy_save_failed_;
    alpha_energy["wallbox_available"]=false;
    auto devices = r["devices"].to<JsonArray>();
    for (unsigned i = 0; i < 2; ++i) {
      const auto &v = views_[i]; const auto &e = config_.endpoints[i];
      auto d = devices.add<JsonObject>();
      d["id"] = i == 0 ? "alphaess" : "acthor";
      d["name"] = i == 0 ? "AlphaESS" : "AC-THOR 9s";
      d["host"] = e.host; d["port"] = e.port; d["unit_id"] = e.unit;
      d["protocol"] = i==1 && config_.acthor_http ? "http" : "modbus";
      d["http_status"] = v.http_status;
      if(i==1) {
        const bool assigned=field_fresh_(v,1,now) && (v.values[1]==0 || v.values[1]==1);
        d["routing_source"]=config_.acthor_http ? "schicht_flag" : "Modbus 1057";
        d["active_load"]=assigned ? (v.values[1]==config_.mqtt.boiler_relay ? "Boiler" : "Puffer") : "Unbekannt";
      }
      d["via_proxy"] = e.via_proxy; d["configured"] = e.host != "0.0.0.0";
      d["connected"] = v.connected; d["message"] = v.message;
      d["attempts"] = v.attempts; d["successes"] = v.successes; d["failures"] = v.failures;
      d["duration_ms"] = v.duration_ms; d["exception"] = v.exception;
      const uint32_t age = now - v.last_ok_ms;
      d["fresh"] = false;
      if (v.have_values) d["age_seconds"] = age / 1000; else d["age_seconds"] = nullptr;
      auto values = d["values"].to<JsonObject>();
      auto quality = d["quality"].to<JsonObject>();
      const std::array<const char *, 6> names{"status_code", "relay_state", "load_state", "power", "solar_share", "grid_share"};
      bool any_fresh=false;
      bool complete=true;
      for (unsigned n=0;n<(i==0 ? telemetry::COUNT : 6U);++n) {
        const char *key=i==0 ? telemetry::NAMES[n] : names[n];
        if (v.known&telemetry::bit(n)) values[key]=v.values[n]; else values[key]=nullptr;
        auto q=quality[key].to<JsonObject>();
        const bool fresh=field_fresh_(v,n,now) && (i!=0 || n<telemetry::PV_TODAY || (alpha_date && alpha_day_energy_.day==alpha_date)); any_fresh|=fresh;
        if (n<(i==0 ? telemetry::PV_DC : 6U)) complete&=fresh;
        q["valid"]=fresh;
        if(i==0 && n>=telemetry::PV_TODAY) {
          q["day_complete"]=bool(alpha_day_energy_.complete&(1U<<(n-telemetry::PV_TODAY)));
          q["method"]=n==telemetry::HOUSE_TODAY ? "counter_balance" : "counter_delta";
        }
        if (v.known&telemetry::bit(n)) q["age_seconds"]=uint32_t(now-v.observed[n])/1000; else q["age_seconds"]=nullptr;
      }
      d["fresh"]=any_fresh;
      d["complete"]=complete;

    }
  });
  xSemaphoreGive(web_mutex_);
  return result;
}

bool Gateway::canHandle(AsyncWebServerRequest *request) const {
  char buffer[AsyncWebServerRequest::URL_BUF_SIZE];
  auto url = request->url_to(buffer);
  if (url == "/") return !request->hasParam("esphome");
  return url == "/favicon.svg" || url == "/apple-touch-icon.png" || url == "/gateway" || url.starts_with("/gateway/");
}

void Gateway::serve_json_(AsyncWebServerRequest *request, int code, const std::string &body) {
  auto *response = request->beginResponse(body.empty() ? 500 : code, "application/json; charset=utf-8",
      body.empty() ? "{\"error\":\"Antwortspeicher erschoepft\"}" : body);
  const char *status = code == 202 ? "202 Accepted" : code == 400 ? "400 Bad Request" :
      code == 403 ? "403 Forbidden" : code == 404 ? "404 Not Found" : code == 405 ? "405 Method Not Allowed" :
      code == 409 ? "409 Conflict" : nullptr;
  if (status && !body.empty()) httpd_resp_set_status(*request, status);
  response->addHeader("Cache-Control", "no-store");
  response->addHeader("X-Content-Type-Options", "nosniff");
  request->send(response);
}

void Gateway::handleBody(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
  if (index == 0) body_request_ = request;
  request_body_.append(data, len, index, total);
}

// This callback runs on ESPHome's 4512-byte httpd stack. Route-bearing
// configuration snapshots must live on the heap, including POST-only locals.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic error "-Wstack-usage=1024"
#endif
void Gateway::handleRequest(AsyncWebServerRequest *request) {
  std::string body;
  const bool complete = body_request_ == request && request_body_.take(request->contentLength(), body);
  body_request_ = nullptr; request_body_.reset();
  char buffer[AsyncWebServerRequest::URL_BUF_SIZE];
  auto url = request->url_to(buffer);
  auto fail = [&](int code, const std::string &message) {
    serve_json_(request, code, web::build_json([&](JsonObject r) { r["error"] = message; }));
  };
  if (request->method() == HTTP_GET) {
    if (url == "/gateway/favicon.svg" || url == "/favicon.svg" ||
        url == "/gateway/apple-touch-icon.png" || url == "/apple-touch-icon.png") {
      const bool favicon = url == "/gateway/favicon.svg" || url == "/favicon.svg";
      auto *response = request->beginResponse(200, favicon ? "image/svg+xml" : "image/png",
          favicon ? GATEWAY_FAVICON : GATEWAY_TOUCH_ICON,
          favicon ? sizeof(GATEWAY_FAVICON) : sizeof(GATEWAY_TOUCH_ICON));
      response->addHeader("Cache-Control", "no-cache");
      response->addHeader("X-Content-Type-Options", "nosniff");
      request->send(response); return;
    }
    if(url=="/gateway/api/wifi/scan") { serve_json_(request,200,scan_json_()); return; }
    if (url == "/" || url == "/gateway" || url == "/gateway/") {
      auto *response = request->beginResponse(200, "text/html; charset=utf-8",
          reinterpret_cast<const uint8_t *>(GATEWAY_PAGE), sizeof(GATEWAY_PAGE) - 1);
      response->addHeader("Cache-Control", "no-store");
      response->addHeader("X-Frame-Options", "DENY");
      response->addHeader("X-Content-Type-Options", "nosniff");
      response->addHeader("Content-Security-Policy", "default-src 'self'; script-src 'self' 'unsafe-inline'; style-src 'self' 'unsafe-inline'; frame-ancestors 'none'");
      request->send(response); return;
    }
    if (url == "/gateway/api/status") { serve_json_(request, 200, status_json_()); return; }
    if (url == "/gateway/api/firmware") { serve_json_(request, 200, firmware_json_()); return; }
    if (url == "/gateway/api/config") {
      xSemaphoreTake(web_mutex_, portMAX_DELAY); auto config = std::make_unique<web::Config>(config_); xSemaphoreGive(web_mutex_);
      serve_json_(request, 200, config_json_(*config, false)); return;
    }
    fail(405, "POST erforderlich"); return;
  }
  if (request->method() != HTTP_POST) { fail(405, "Methode nicht erlaubt"); return; }
  const auto origin = request->get_header("Origin"), host = request->get_header("Host"), token = request->get_header("X-Gateway-Token");
  if (!origin || !host || !token || !web::allow_write(*origin, *host, *token, csrf_)) { fail(403, "Seite neu laden und erneut versuchen"); return; }
  const auto content_type = request->get_header("Content-Type");
  if (!complete || !content_type || content_type->find("application/json") != 0 ||
      request->contentLength() > web::HttpRequestBody::MAX_BYTES) { fail(400, "Vollstaendiges JSON erforderlich"); return; }
  if(url=="/gateway/api/wifi/scan") {
    if(!json::parse_json(body,[](JsonObject r){return r.size()==0;})) { fail(400,"Leeres JSON-Objekt erwartet"); return; }
    xSemaphoreTake(web_mutex_,portMAX_DELAY);
    const bool blocked=scan_busy_ || restart_requested_.load() || firmware_action_ || firmware_state_.checking || firmware_state_.installing ||
        (scan_started_ && uint32_t(millis()-scan_started_)<10000U);
    if(!blocked) { scan_busy_=true; scan_started_=millis(); scan_error_.clear(); scan_networks_.clear(); scan_requested_=true; }
    xSemaphoreGive(web_mutex_);
    if(blocked) { fail(409,"WLAN-Suche oder Systemvorgang bereits aktiv; bitte kurz warten"); return; }
    serve_json_(request,202,"{\"accepted\":true}"); return;
  }
  if (url == "/gateway/api/firmware/check" || url == "/gateway/api/firmware/install") {
    const bool install = url == "/gateway/api/firmware/install";
    std::string version, error;
    const bool valid = json::parse_json(body, [&](JsonObject r) {
      if (!install) return r.size() == 0;
      if (r.size() != 2 || !r["confirm"].is<bool>() || !r["confirm"].as<bool>() || !r["version"].is<const char *>()) return false;
      version = r["version"].as<std::string>(); return version.size() <= 32;
    });
    if (!valid) { fail(400, "Angezeigte Version und Bestaetigung erforderlich"); return; }
    if (!firmware_request_(install, version, error)) { fail(409, error); return; }
    serve_json_(request, 202, "{\"accepted\":true}"); return;
  }
  if (url == "/gateway/api/poll") {
    if (!json::parse_json(body, [](JsonObject r) { return r.size() == 0; })) { fail(400, "Leeres JSON-Objekt erwartet"); return; }
    if (paused_.load() || restart_requested_.load()) { fail(409, "Gateway wird neu gestartet oder aktualisiert"); return; }
    update(); serve_json_(request, 202, "{\"accepted\":true}"); return;
  }
  if (url != "/gateway/api/config") { fail(404, "Nicht gefunden"); return; }
  xSemaphoreTake(web_mutex_, portMAX_DELAY);
  auto next = std::make_unique<web::Config>();
  std::string error;
  if (!decode_config_(body, config_, *next, error)) { xSemaphoreGive(web_mutex_); fail(400, error); return; }
  error=web::validate_proxy(*next,web_ip_);
  if (!error.empty()) { xSemaphoreGive(web_mutex_); fail(400,error); return; }
  if (next->revision != config_.revision || config_.revision == UINT32_MAX || restart_requested_.load() ||
      scan_busy_ || firmware_action_ || firmware_state_.checking || firmware_state_.installing) {
    xSemaphoreGive(web_mutex_); fail(409, "Einrichtung geaendert oder Vorgang aktiv; neu laden"); return;
  }
  ++next->revision;
  if (!save_config_(*next)) { xSemaphoreGive(web_mutex_); fail(500, "Speichern fehlgeschlagen; bisheriger Stand bleibt aktiv"); return; }
  config_ = *next;
  restart_requested_ = true;
  xSemaphoreGive(web_mutex_);
  serve_json_(request, 200, "{\"saved\":true,\"restarting\":true}");
}
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
}  // namespace esphome::alphaess_gateway
