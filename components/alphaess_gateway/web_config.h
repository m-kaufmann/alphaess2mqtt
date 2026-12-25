#pragma once
#include <array>
#include <cstdint>
#include <string>
#include "alpha_profile.h"

namespace esphome::alphaess_gateway::web {
struct Network { std::string ssid, password; };
struct Endpoint { std::string host = "0.0.0.0"; uint16_t port = 502; uint8_t unit = 1; bool via_proxy = false; };
struct Mqtt {
  bool enabled=false, tls=true;
  uint16_t port=8883, interval=30;
  uint8_t boiler_relay=0;
  std::string host, username, password, alpha_base, acthor_topic, status_base;
};
struct Config {
  uint32_t revision = 0;
  std::string name = "AlphaESS2MQTT";
  uint16_t poll_seconds = 5;
  bool wifi_configured = false;
  uint8_t pv_meter_mode=0;
  Mqtt mqtt;
  std::array<Network, 2> wifi{};
  std::array<Endpoint, 2> endpoints{};
  Config() { endpoints[0].unit = 85; }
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
inline bool topic(const std::string &value, bool optional=true) {
  if (value.empty()) return optional;
  if (!clean_text(value,180) || value.front()=='/' || value.back()=='/' || value.find("//")!=std::string::npos) return false;
  for (unsigned char c:value) if (c<=32 || c=='+' || c=='#') return false;
  return true;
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
  if (!topic(m.alpha_base) || !topic(m.acthor_topic) || !topic(m.status_base)) return "MQTT-Topic ungueltig";
  if (m.enabled && (m.host.empty() || m.status_base.empty() || (m.alpha_base.empty() && m.acthor_topic.empty()))) return "MQTT benoetigt Broker, Statusbasis und mindestens eine Ausgabe";
  if (!m.acthor_topic.empty()) {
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
  const auto mqtt_error=validate_mqtt(config.mqtt);
  if (!mqtt_error.empty()) return mqtt_error;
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
