#include "route_config_json.h"
#include "http_request_body.h"
#include <cassert>
#include <iostream>
using namespace esphome::alphaess_gateway;
int main() {
  JsonDocument document;
  auto rows=document.to<JsonArray>();
  for(unsigned n=0;n<web::LEGACY_ROUTE_COUNT;++n) {
    auto row=rows.add<JsonObject>();row["id"]=web::route_id(web::route_index(n,6));
    row["enabled"]=n%2==0; row["topic"]="old/custom/"+std::to_string(n);
  }
  web::Mqtt restored;
  assert(web::read_routes(rows,6,restored));
  for(unsigned n=0;n<32;++n) {
    const auto &route=restored.routes[web::route_index(n,6)];
    assert(route.enabled==(n%2==0) && route.topic=="old/custom/"+std::to_string(n));
  }
  for(unsigned n=telemetry::LEGACY_ALPHA_COUNT;n<telemetry::COUNT;++n)
    assert(!restored.routes[n].enabled && restored.routes[n].topic.empty());
  assert(!web::read_routes(rows,7,restored));
  const auto saved=restored.routes;
  rows[21]["id"]="alphaess.pv4_power";
  assert(!web::read_routes(rows,6,restored));
  for(unsigned n=0;n<web::ROUTE_COUNT;++n) assert(restored.routes[n].topic==saved[n].topic);
  document.clear(); rows=document.to<JsonArray>();
  for(unsigned n=0;n<web::ROUTE_COUNT;++n) {
    auto row=rows.add<JsonObject>(); row["id"]=web::route_id(n); row["enabled"]=true;
    row["topic"]=std::string(177,'a')+"/"+(n<10?"0":"")+std::to_string(n);
  }
  assert(web::read_routes(rows,7,restored));
  restored.enabled=true; restored.routes_configured=true; restored.host="broker.example"; restored.status_base="gateway/status";
  assert(web::validate_mqtt(restored).empty());
  assert(measureJson(document)+2048<web::HttpRequestBody::MAX_BYTES);
  rows[0]["enabled"]="true"; assert(!web::read_routes(rows,7,restored));
  std::cout << "Actual ArduinoJson v6/v7 route migration preserves every custom topic and enable flag; new routes stay off\n";
}
