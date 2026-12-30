#include "route_config_json.h"
#include "http_request_body.h"
#include <cassert>
#include <iostream>
using namespace esphome::alphaess_gateway;
int main() {
  for(unsigned schema:{5U,6U,7U,8U}) {
    JsonDocument document; auto rows=document.to<JsonArray>();
    const unsigned count=web::route_count(schema);
    for(unsigned position=0;position<count;++position) {
      auto row=rows.add<JsonObject>();row["id"]=web::route_id(web::route_index(position,schema));
      row["enabled"]=position%2==0; row["topic"]="unchanged/custom/"+std::to_string(position);
    }
    web::Mqtt restored;
    assert(web::read_routes(rows,schema,restored));
    for(unsigned position=0;position<count;++position) {
      const auto &route=restored.routes[web::route_index(position,schema)];
      assert(route.enabled==(position%2==0) && route.topic=="unchanged/custom/"+std::to_string(position));
    }
    if(schema<8) for(unsigned n=43;n<47;++n) assert(!restored.routes[n].enabled && restored.routes[n].topic.empty());
    if(schema<7) for(unsigned n=telemetry::LEGACY_ALPHA_COUNT;n<telemetry::COUNT;++n)
      assert(!restored.routes[n].enabled && restored.routes[n].topic.empty());
    const auto saved=restored.routes;
    rows[0]["id"]="acthor.power";assert(!web::read_routes(rows,schema,restored));
    for(unsigned n=0;n<web::ROUTE_COUNT;++n) assert(restored.routes[n].topic==saved[n].topic && restored.routes[n].enabled==saved[n].enabled);
  }
  JsonDocument document; auto rows=document.to<JsonArray>();
  for(unsigned n=0;n<web::ROUTE_COUNT;++n) {
    auto row=rows.add<JsonObject>(); row["id"]=web::route_id(n);row["enabled"]=true;
    row["topic"]=std::string(177,'a')+"/"+(n<10?"0":"")+std::to_string(n);
  }
  web::Mqtt restored; assert(web::read_routes(rows,8,restored));
  assert(!web::read_routes(rows,7,restored));
  restored.enabled=true;restored.routes_configured=true;restored.host="broker.example";restored.status_base="gateway/status";
  assert(web::validate_mqtt(restored).empty());
  assert(measureJson(document)+2048<web::HttpRequestBody::MAX_BYTES);
  rows[0]["enabled"]="true";assert(!web::read_routes(rows,8,restored));
  assert(web::route_id(42)=="acthor.oxolon_json");
  std::cout<<"Actual ArduinoJson v5/v6/v7/v8 migration preserves old routes; four source routes stay off; JSON stays at 42\n";
}
