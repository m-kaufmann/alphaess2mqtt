#include "web_config.h"
#include "http_request_body.h"
#include <cassert>
#include <iostream>
using namespace esphome::alphaess_gateway::web;
int main() {
  Config config;
  assert(config.acthor_http && config.endpoints[1].port==80);
  config.endpoints[1].via_proxy=true; assert(!validate(config).empty());
  config.endpoints[1].via_proxy=false;
  assert(validate(config).empty());
  for (const auto *ip : {"0.0.0.0", "192.0.2.10", "255.255.255.255"}) assert(ipv4(ip));
  for (const auto *ip : {"", "1.2.3", "1.2.3.4.", "01.2.3.4", "256.0.0.1", "127.0.0.1:502", "host", "1.2.3.-1"}) assert(!ipv4(ip));
  config.poll_seconds = 4; assert(!validate(config).empty());
  config.poll_seconds = 301; assert(!validate(config).empty());
  config.poll_seconds = 5; config.endpoints[0].unit = 0; assert(!validate(config).empty());
  config.endpoints[0].unit = 85; config.endpoints[1].port = 0; assert(!validate(config).empty());
  config.endpoints[1].port = 502; config.name = " "; assert(!validate(config).empty());
  config.name = std::string(65, 'a'); assert(!validate(config).empty());
  config.name = "Gateway"; config.wifi[0].password = "orphaned"; assert(!validate(config).empty());
  Network old{"Test network", "example-password"}, next;
  assert(network_update(old, old.ssid, "", false, next) && next.password == old.password);
  assert(!network_update(old, "New network", "", false, next));
  assert(!network_update(old, old.ssid, "short", false, next));
  assert(!network_update(old, old.ssid, "unexpected-password", true, next));
  assert(network_update(old, "Open network", "", true, next) && next.password.empty());
  assert(network_update(old, "", "", false, next) && next.ssid.empty() && next.password.empty());
  assert(network_update(old, "New network", "new-example-password", false, next));
  Mqtt broker; broker.host="broker.example"; broker.password="test-password";
  Mqtt changed=broker;
  assert(mqtt_password_update(broker,changed,"",false) && changed.password==broker.password);
  changed.host="other.example";
  assert(!mqtt_password_update(broker,changed,"",false));
  assert(mqtt_password_update(broker,changed,"",true) && changed.password.empty());
  assert(mqtt_password_update(broker,changed,"replacement-password",false));
  assert(!mqtt_password_update(broker,changed,"unexpected-password",true));
  assert(allow_write("http://gateway.local", "gateway.local", "token", "token"));
  assert(allow_write("http://127.0.0.1:8766", "127.0.0.1:8766", "token", "token"));
  assert(!allow_write("http://evil.example", "gateway.local", "token", "token"));
  assert(!allow_write("http://gateway.local", "gateway.local", "wrong", "token"));
  assert(!allow_write("http://gateway.local:80", "gateway.local", "token", "token"));
  assert(!allow_write("http://gateway.local", "gateway.local", "", ""));
  HttpRequestBody body;
  const uint8_t bytes[]{'{','}'};
  std::string result;
  body.append(bytes, 1, 0, 2); assert(!body.take(2, result));
  body.append(bytes, 1, 0, 2); body.append(bytes+1, 1, 1, 2);
  assert(body.take(2, result) && result == "{}");
  body.append(bytes, 1, 0, 2); body.append(bytes+1, 1, 0, 2); assert(!body.take(2, result));
  body.append(bytes, 1, 0, HttpRequestBody::MAX_BYTES+1); assert(!body.take(HttpRequestBody::MAX_BYTES+1, result));
  std::cout << "Web configuration, password preservation, origin/token and bounded body tests passed\n";
}
