#pragma once
#include <array>
#include <cstdint>
#include <string>
#include "alpha_profile.h"

namespace esphome::alphaess_gateway::web {
struct Network { std::string ssid, password; };
struct Endpoint { std::string host = "0.0.0.0"; uint16_t port = 502; uint8_t unit = 1; bool via_proxy = false; };
struct Proxy { bool enabled=false; uint16_t port=502; std::string client_ip; };
constexpr unsigned SCHEMA7_ROUTE_COUNT=telemetry::COUNT+11;
constexpr unsigned ACTHOR_JSON_ROUTE=telemetry::COUNT+10;
constexpr unsigned ROUTE_COUNT=SCHEMA7_ROUTE_COUNT+4;
struct Route { bool enabled=false; std::string topic; };
inline std::string route_id(unsigned n) {
  if(n<telemetry::COUNT) return std::string("alphaess.")+telemetry::NAMES[n];
  constexpr const char *names[]={"status_code","relay_state","load_state","power","solar_share","grid_share","boiler_power","puffer_power","boiler_energy_today","puffer_energy_today","oxolon_json","boiler_solar_energy_today","boiler_grid_energy_today","puffer_solar_energy_today","puffer_grid_energy_today"};
  return std::string("acthor.")+names[n-telemetry::COUNT];
}
constexpr unsigned LEGACY_ROUTE_COUNT=telemetry::LEGACY_ALPHA_COUNT+11;
inline unsigned route_count(unsigned schema) { return schema>=8 ? ROUTE_COUNT : schema>=7 ? SCHEMA7_ROUTE_COUNT : LEGACY_ROUTE_COUNT; }
inline unsigned route_index(unsigned position,unsigned schema) {
  return schema>=7 || position<telemetry::LEGACY_ALPHA_COUNT ? position : telemetry::COUNT+position-telemetry::LEGACY_ALPHA_COUNT;
}
struct Mqtt {
  bool routes_configured=false;
  std::array<Route,ROUTE_COUNT> routes{};
  bool enabled=false, tls=true;
  uint16_t port=8883, interval=30;
  uint8_t boiler_relay=0;
  std::string host, username, password, alpha_base, acthor_base, acthor_topic, status_base;
};
struct Config {
  uint32_t revision = 0;
  std::string name = "AlphaESS2MQTT";
  uint16_t poll_seconds = 5;
  bool wifi_configured = false;
  bool acthor_http = true;
  uint8_t pv_meter_mode=0;
  Mqtt mqtt;
  Proxy proxy;
  std::array<Network, 2> wifi{};
  std::array<Endpoint, 2> endpoints{};
  Config() { endpoints[0].unit = 85; endpoints[1].port = 80; }
};
inline bool ipv4(const std::string &text) {
  unsigned groups = 0, number = 0, digits = 0;
  for (size_t i = 0; i <= text.size(); ++i) {
    const char c = i == text.size() ? '.' : text[i];
    if (c == '.') {
      if (!digits || ++groups > 4) return false;
      digits = number = 0;
    } else {
      if (c < '0' || c > '9' || digits == 3 || (digits && number == 0)) return false;
      number = number * 10U + unsigned(c - '0');
      if (number > 255) return false;
      ++digits;
    }
  }
  return groups == 4;
}
inline bool clean_text(const std::string &value, size_t limit) {
  if (value.size() > limit || value.find('\0') != std::string::npos) return false;
  for (unsigned char c : value) if (c < 32 || c == 127) return false;
  return true;
}
inline bool unicast_ipv4(const std::string &value) {
  if (!ipv4(value)) return false;
  unsigned first=0;
  for (const char c:value) { if (c=='.') break; first=first*10+unsigned(c-'0'); }
  return first>0 && first<224 && first!=127 && value!="255.255.255.255";
}
inline std::string validate_proxy(const Config &c,const std::string &station_ip="") {
  const auto &p=c.proxy;
  if (!p.port || p.port==80 || p.port==3232 || (!p.client_ip.empty() && !unicast_ipv4(p.client_ip))) return "Proxy-Port oder AC-THOR-IP ungueltig";
  if (!p.enabled) return "";
  if (!unicast_ipv4(c.endpoints[0].host) || !unicast_ipv4(p.client_ip) || c.endpoints[0].via_proxy) return "Interner Proxy benoetigt direkten AlphaESS-Upstream und zugelassene AC-THOR-IP";
  if (c.endpoints[1].host==c.endpoints[0].host) return "AC-THOR-Leseziel darf nicht AlphaESS-Upstream sein";
  if (c.endpoints[0].host==p.client_ip || c.endpoints[0].host=="192.168.4.1" || c.endpoints[0].host==station_ip || p.client_ip==station_ip || p.client_ip=="192.168.4.1") return "Proxy-Selbstverbindung oder Schleife unzulaessig";
  return "";
}
inline bool topic(const std::string &value, bool optional=true) {
  if (value.empty()) return optional;
  if (!clean_text(value,180) || value.front()=='/' || value.back()=='/' || value.find("//")!=std::string::npos) return false;
  for (unsigned char c:value) if (c<=32 || c=='+' || c=='#') return false;
  return true;
}
inline std::string normalize_base(std::string value) {
  while(!value.empty() && value.back()=='/') value.pop_back();
  return value;
}
inline Route effective_route(const Mqtt &m,unsigned n) {
  if(m.routes_configured) return m.routes[n];
  if(n<telemetry::LEGACY_ALPHA_COUNT && !m.alpha_base.empty()) return {true,m.alpha_base+"/"+telemetry::NAMES[n]};
  if(n==ACTHOR_JSON_ROUTE && !m.acthor_topic.empty()) return {true,m.acthor_topic};
  return {};
}
inline bool mqtt_password_update(const Mqtt &old, Mqtt &next, const std::string &password, bool clear) {
  if (!clean_text(password,128) || (clear && !password.empty())) return false;
  const bool same=next.host==old.host && next.port==old.port && next.tls==old.tls && next.username==old.username;
  if (clear) next.password.clear();
  else if (!password.empty()) next.password=password;
  else if (same) next.password=old.password;
  else if (!old.password.empty()) return false;
  else next.password.clear();
  return true;
}
inline std::string validate_mqtt(const Mqtt &m) {
  if (!clean_text(m.host,253) || !clean_text(m.username,128) || !clean_text(m.password,128) || !m.port || m.interval<30 || m.interval>300 || m.boiler_relay>1)
    return "MQTT-Verbindung oder Intervall ungueltig";
  for (unsigned char c:m.host) if (!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='.'||c=='-'||c=='_')) return "MQTT-Host ungueltig";
  if (!topic(m.alpha_base) || !topic(m.acthor_base) || !topic(m.acthor_topic) || !topic(m.status_base)) return "MQTT-Topic ungueltig";
  bool any=false;
  for(unsigned n=0;n<ROUTE_COUNT;++n) {
    const auto r=effective_route(m,n);
    if(!topic(r.topic) || (r.enabled && r.topic.empty())) return "Messwert-Topic ungueltig";
    if(!r.enabled) continue;
    any=true;
    if(r.topic==m.status_base+"/quality" || r.topic==m.status_base+"/availability") return "Messwert- und Status-Topics kollidieren";
    for(unsigned j=0;j<n;++j) { const auto other=effective_route(m,j); if(other.enabled && other.topic==r.topic) return "Doppelte Messwert-Topics"; }
  }
  if (m.enabled && (m.host.empty() || m.status_base.empty() || !any)) return "MQTT benoetigt Broker, Statusbasis und mindestens eine Ausgabe";
  if (!m.routes_configured && !m.acthor_topic.empty()) {
    for (const char *name:telemetry::NAMES) if (m.acthor_topic==m.alpha_base+"/"+name) return "MQTT-Topics kollidieren";
    for (const char *name:{"/availability","/quality"}) if (m.acthor_topic==m.status_base+name) return "MQTT-Topics kollidieren";
  }
  return "";
}
inline bool network_update(const Network &previous, const std::string &ssid,
                           const std::string &password, bool open, Network &out) {
  Network next;
  next.ssid = ssid;
  if (ssid.empty() || open) {
    if (!password.empty()) return false;
  } else if (!password.empty()) next.password = password;
  else if (ssid == previous.ssid && !previous.password.empty()) next.password = previous.password;
  else return false;
  if (!clean_text(next.ssid, 32) || !clean_text(next.password, 63) ||
      (!next.password.empty() && next.password.size() < 8)) return false;
  out = next;
  return true;
}
inline std::string validate(const Config &config) {
  const auto proxy_error=validate_proxy(config);
  if (!proxy_error.empty()) return proxy_error;
  const auto mqtt_error=validate_mqtt(config.mqtt);
  if (!mqtt_error.empty()) return mqtt_error;
  if (config.acthor_http && config.endpoints[1].via_proxy) return "AC-THOR HTTP benoetigt direkten lokalen Zugriff";
  if (config.pv_meter_mode>3) return "PV-Meter-Rolle ungueltig";
  if (config.name.empty() || config.name.find_first_not_of(' ') == std::string::npos || !clean_text(config.name, 64)) return "Gateway-Name ungueltig";
  if (config.poll_seconds < 5 || config.poll_seconds > 300) return "Abfrageintervall muss 5 bis 300 Sekunden betragen";
  for (const auto &e : config.endpoints)
    if (!ipv4(e.host) || e.port == 0 || e.unit == 0 || e.unit > 247) return "Modbus-Endpunkt ungueltig";
  for (const auto &w : config.wifi) {
    if (!clean_text(w.ssid, 32) || !clean_text(w.password, 63) ||
        (w.ssid.empty() && !w.password.empty()) || (!w.password.empty() && w.password.size() < 8))
      return "WLAN-Name oder Passwort ungueltig";
  }
  return "";
}
inline bool allow_write(const std::string &origin, const std::string &host,
                        const std::string &token, const std::string &expected) {
  return !host.empty() && !expected.empty() && origin == "http://" + host && token == expected;
}
}  // namespace esphome::alphaess_gateway::web
