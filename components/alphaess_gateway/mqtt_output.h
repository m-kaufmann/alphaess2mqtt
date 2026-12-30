#pragma once
#include "web_config.h"
#include "day_energy.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace esphome::alphaess_gateway::telemetry {
struct Message { std::string topic,payload; };
inline std::string number(double value) {
  if (!std::isfinite(value)) return "";
  char text[48]; std::snprintf(text,sizeof(text),"%.3f",value==0 ? 0 : value);
  std::string result=text;
  while (result.back()=='0') result.pop_back();
  if (result.back()=='.') result.pop_back();
  return result;
}
inline bool timestamp(const std::string &text) {
  if (text.size()!=19) return false;
  for (unsigned i=0;i<19;++i) {
    if (i==4 || i==7) { if (text[i]!='-') return false; }
    else if (i==10) { if (text[i]!=' ') return false; }
    else if (i==13 || i==16) { if (text[i]!=':') return false; }
    else if (text[i]<'0' || text[i]>'9') return false;
  }
  return true;
}
// Every returned message is QoS 0, retain=false. Never emit null, NaN or a text substitute.
inline std::vector<Message> messages(const web::Mqtt &config,
    const std::array<double,COUNT> &alpha, uint32_t valid,
    const std::array<double,COUNT> &acthor, bool acthor_valid,
    const DayEnergy &energy, const std::string &stamp, uint32_t acthor_fields=0, uint32_t alpha_day=0, const SupplyEnergy *supply=nullptr) {
  std::vector<Message> result;
  if (!config.enabled) return result;
  if (!config.routes_configured && !config.alpha_base.empty()) for (unsigned n=0;n<LEGACY_ALPHA_COUNT;++n) {
    if (!(valid&bit(n))) continue;
    const auto value=number(alpha[n]);
    if (!value.empty()) result.push_back({config.alpha_base+"/"+NAMES[n],value});
  }
  uint32_t date=0;
  if(timestamp(stamp)) for(unsigned i:{0U,1U,2U,3U,5U,6U,8U,9U}) date=date*10+unsigned(stamp[i]-'0');
  const bool observed_day=date && energy.day==date && std::isfinite(energy.boiler) && std::isfinite(energy.puffer) &&
      energy.boiler>=0 && energy.puffer>=0 && energy.boiler<=1000 && energy.puffer<=1000;
  const auto json_route=web::effective_route(config,web::ACTHOR_JSON_ROUTE);
  if (json_route.enabled && acthor_valid && observed_day &&
      (acthor[1]==0 || acthor[1]==1) && std::isfinite(acthor[3]) && acthor[3]>=0 && acthor[3]<=11000) {
    const bool boiler=acthor[1]==config.boiler_relay;
    // Same five-field contract as the HASS publisher. Partial-day quality stays on /quality.
    std::string body="{\"zeitstempel\":\""+stamp+"\",\"puffer_leistung\":"+number(boiler?0:acthor[3])+",\"boiler_leistung\":"+number(boiler?acthor[3]:0)+
        ",\"puffer_energie_heute\":"+number(energy.puffer)+",\"boiler_energie_heute\":"+number(energy.boiler)+"}";
    result.push_back({json_route.topic,body});
  }
  if(config.routes_configured) for(unsigned n=0;n<web::ROUTE_COUNT;++n) {
    if(n==web::ACTHOR_JSON_ROUTE) continue;
    const auto route=web::effective_route(config,n);
    if(!route.enabled || route.topic.empty()) continue;
    double value=0; bool good=false;
    if(n<COUNT) { good=(valid&bit(n)) && (n<PV_TODAY || (date && alpha_day==date)); value=alpha[n]; }
    else {
      const unsigned field=n-COUNT;
      if(field<6) { good=acthor_fields&bit(field); value=acthor[field]; }
      else if(field<8) { good=acthor_valid; value=(acthor[1]==config.boiler_relay)==(field==6) ? acthor[3] : 0; }
      else if(field<10) {
        good=energy.complete && energy.day==date && date;
        value=field==8?energy.boiler:energy.puffer;
      } else if(supply && field>=11 && field<=14) {
        const bool solar=(field-11)%2==0, boiler=field<13;
        const auto &part=solar ? supply->solar : supply->grid;
        good=part.known && part.complete && date && part.day==date && acthor_valid &&
            (acthor_fields&bit(solar ? 4 : 5));
        value=boiler ? part.boiler : part.puffer;
      }
    }
    const auto payload=good?number(value):std::string();
    if(!payload.empty()) result.push_back({route.topic,payload});
  }
  return result;
}
struct EnergyDisk { uint32_t magic=0x41453231,day=0; double boiler=0,puffer=0; };
}  // namespace esphome::alphaess_gateway::telemetry
