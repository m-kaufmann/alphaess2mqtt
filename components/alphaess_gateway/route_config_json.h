#pragma once
#include "web_config.h"
#include <ArduinoJson.h>

namespace esphome::alphaess_gateway::web {
// v5/v6 positions map to unchanged IDs; v7 keeps all 43 positions. New v8 routes stay off.
inline bool read_routes(JsonVariantConst value,unsigned schema,Mqtt &target) {
  const unsigned count=route_count(schema);
  if(!value.is<JsonArrayConst>() || value.size()!=count) return false;
  std::array<Route,ROUTE_COUNT> restored{};
  for(unsigned position=0;position<count;++position) {
    const unsigned n=route_index(position,schema);
    const auto row=value[position];
    if(!row.is<JsonObjectConst>() || row.size()!=3 || !row["id"].is<const char *>() ||
       row["id"].as<std::string>()!=route_id(n) || !row["enabled"].is<bool>() ||
       !row["topic"].is<const char *>()) return false;
    restored[n]={row["enabled"].as<bool>(),row["topic"].as<std::string>()};
  }
  target.routes=std::move(restored);
  return true;
}
}  // namespace esphome::alphaess_gateway::web
