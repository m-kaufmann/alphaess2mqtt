#pragma once
#include <array>
#include <cstdint>
#include <string>

namespace esphome::alphaess_gateway::web {
struct Network { std::string ssid, password; };
struct Endpoint { std::string host = "0.0.0.0"; uint16_t port = 502; uint8_t unit = 1; bool via_proxy = false; };
struct Config {
  uint32_t revision = 0;
  std::string name = "AlphaESS2MQTT";
  uint16_t poll_seconds = 5;
  bool wifi_configured = false;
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
