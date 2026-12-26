#pragma once
#include <ArduinoJson.h>
#include <array>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>

namespace esphome::alphaess_gateway::acthor {
struct Values { std::array<double,6> values{}; uint32_t valid=0; bool identity=false; };
struct JsonInput {
  const std::string &body; size_t position=0;
  int read() { return position<body.size() ? static_cast<unsigned char>(body[position++]) : -1; }
  int peek() { return position<body.size() ? static_cast<unsigned char>(body[position]) : -1; }
  size_t readBytes(char *buffer,size_t size) {
    size=std::min(size,body.size()-position); std::memcpy(buffer,body.data()+position,size); position+=size; return size;
  }
};
// Independent validity bits: absent/null/string powers must never become zero.
inline Values decode_http(const std::string &body) {
  Values out;
  if (body.empty() || body.size()>8192) return out;
  JsonDocument doc;
  JsonInput input{body};
  if (deserializeJson(doc,input,DeserializationOption::NestingLimit(6)) || !doc.is<JsonObject>()) return out;
  while (input.position<body.size()) if (std::string(" \r\n\t").find(body[input.position++])==std::string::npos) return out;
  if (!doc["device"].is<const char *>() || std::strcmp(doc["device"].as<const char *>(),"ACTHOR") ||
      !doc["acthor9s"].is<unsigned>() || doc["acthor9s"].as<unsigned>()<1 || doc["acthor9s"].as<unsigned>()>2) return out;
  out.identity=true;
  auto number=[&](unsigned field,const char *key,unsigned maximum) {
    const auto value=doc[key];
    if (value.is<unsigned>() && value.as<unsigned>()<=maximum) { out.values[field]=value.as<unsigned>(); out.valid|=1U<<field; }
  };
  number(0,"ps_state",65535);
  number(1,"rel1_out",1);
  if (!(out.valid&2) && doc["rel1_out"].is<const char *>()) {
    const std::string relay=doc["rel1_out"].as<const char *>();
    if (relay=="0000" || relay=="0001") { out.values[1]=relay=="0001" ? 1 : 0; out.valid|=2; }
  }
  if (doc["load_state"].is<const char *>()) {
    const std::string load=doc["load_state"].as<const char *>();
    if (load.size()==11 && load[0]=='1' && load[1]==':' && load[3]==' ' && load[4]=='2' && load[5]==':' &&
        load[7]==' ' && load[8]=='3' && load[9]==':' && (load[2]=='0'||load[2]=='1') &&
        (load[6]=='0'||load[6]=='1') && (load[10]=='0'||load[10]=='1')) {
      out.values[2]=unsigned(load[2]-'0')|unsigned(load[6]-'0')<<1|unsigned(load[10]-'0')<<2; out.valid|=4;
    }
  }
  number(3,"power_ac9",18000); number(4,"power_solar_ac9",18000); number(5,"power_grid_ac9",18000);
  if ((out.valid&56)==56 && std::abs(out.values[3]-out.values[4]-out.values[5])>1) out.valid&=~56U;
  return out;
}
}  // namespace esphome::alphaess_gateway::acthor
