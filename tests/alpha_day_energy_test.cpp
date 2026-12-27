#include "alpha_day_energy.h"
#include "alpha_profile.h"
#include "mqtt_output.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace esphome::alphaess_gateway;
int main() {
  using namespace telemetry;
  const auto near=[](double a,double b){return std::abs(a-b)<1e-8;};
  std::array<double,6> input{100,200,30,40,50,3600};
  AlphaDayEnergy e;
  e.observe(1000,1800000000,20261227,36000,input,63,13000);
  assert(e.known==63 && !e.complete && e.values[0]==0);  // A real zero is known, never an imported app total.
  input[0]+=.02; input[1]+=.03;
  e.observe(11000,1800000010,20261227,36010,input,63,13000);
  assert(near(e.values[0],.02) && near(e.values[1],.03) && near(e.values[5],.01));
  input[0]+=.1;
  e.observe(31000,1800000030,20261227,36030,input,63,13000);
  assert(near(e.values[0],.12) && near(e.values[5],.01)); // Native counters bridge a same-day gap; house integration cannot.
  auto saved=e.checkpoint(123);
  AlphaDayEnergy restored;
  assert(!restored.restore(saved,124));
  assert(restored.restore(saved,123));
  input[0]+=.2;
  restored.observe(1000,1800000100,20261227,36100,input,63,13000);
  assert(near(restored.values[0],.32) && near(restored.values[5],.01));
  auto broken=saved; broken.energy[0]=std::numeric_limits<double>::quiet_NaN();
  assert(!restored.restore(broken,123));

  AlphaDayEnergy boundary;
  boundary.observe(1000,1800000000,20261227,86398,input,63,13000);
  input[0]+=.1;
  boundary.observe(6000,1800000005,20261228,3,input,63,13000);
  assert(boundary.complete==63 && near(boundary.values[0],.06) && near(boundary.values[5],.003));
  saved=boundary.checkpoint(123);
  assert(restored.restore(saved,123) && restored.complete==31); // Counter origin survives restart; unobserved house interval does not.
  input[1]+=.2;
  restored.observe(1000,1800000100,20261228,98,input,63,13000);
  assert(near(restored.values[1],.2) && restored.complete==31);
  input[0]=1; // Counter reset: retain only the observed portion, clear full-day claim.
  restored.observe(2000,1800000101,20261228,99,input,63,13000);
  assert(!(restored.complete&1U) && near(restored.values[0],.06));
  restored.observe(3000,1800000102,20261228,100,input,0,13000);
  input[2]=std::numeric_limits<double>::quiet_NaN();
  restored.observe(4000,1800000103,20261228,101,input,63,13000);
  assert(std::isfinite(restored.values[2]));
  restored.observe(5000,1800000104,0,0,input,63,13000); assert(!restored.complete);
  restored.observe(6000,1800000105,20261229,1,input,63,13000); assert(!restored.complete);

  std::array<double,COUNT> values{};
  values[PV1]=103; values[PV2]=242; values[PV3]=246; values[PV4]=0; values[PV_METER]=175;
  values[GRID]=794; values[INV_POWER]=561; values[BAT_POWER]=-29;
  auto valid=bit(PV1)|bit(PV2)|bit(PV3)|bit(PV4)|bit(PV_METER)|bit(GRID)|bit(INV_POWER)|bit(BAT_POWER);
  valid=derive(values,valid,2);
  assert(values[PV_DC]==591 && values[PV_TOTAL]==766 && values[HOUSE]==1530);
  assert(values[GRID_IMPORT_POWER]==794 && values[GRID_EXPORT_POWER]==0 && values[BAT_CHARGE_POWER]==29 && values[BAT_DISCHARGE_POWER]==0);
  assert(!(derive(values,valid&~bit(PV4),2,true)&bit(PV_DC)));
  assert(derived_inputs(PV_DC,2,true)&bit(PV4));
  assert(derived_inputs(PV_TOTAL,2,true)&bit(PV_METER));
  assert(!(derived_inputs(PV_DC,2,false)&bit(PV_METER)));
  assert(derived_inputs(GRID_IMPORT_POWER,2,true)==bit(GRID));
  assert(derived_inputs(BAT_CHARGE_POWER,2,true)==bit(BAT_POWER));
  uint16_t pv4[]{0,0}; assert(decode({0x42b,2},pv4,values)==bit(PV4));
  pv4[0]=pv4[1]=0xffff; assert(!decode({0x42b,2},pv4,values));
  static_assert(COUNT==32 && HOUSE_TODAY==31,"Check the high validity bit and route migration");
  assert(bit(HOUSE_TODAY)==0x80000000U);
  web::Mqtt mqtt; mqtt.enabled=true; mqtt.routes_configured=true;
  mqtt.routes[HOUSE_TODAY]={true,"test/house/today"}; values[HOUSE_TODAY]=0;
  DayEnergy heater; std::array<double,COUNT> ac{};
  auto output=messages(mqtt,values,bit(HOUSE_TODAY),ac,false,heater,"2026-12-27 12:00:00",0,20261227);
  assert(output.size()==1 && output[0].payload=="0");
  assert(messages(mqtt,values,bit(HOUSE_TODAY),ac,false,heater,"2026-12-28 00:00:00",0,20261227).empty());
  assert(messages(mqtt,values,0,ac,false,heater,"2026-12-27 12:00:00").empty());
  assert(web::route_count(6)==32 && web::route_count(7)==43);
  for(unsigned n=0;n<32;++n) {
    const unsigned mapped=web::route_index(n,6);
    if(n<21) assert(mapped==n); else assert(web::route_id(mapped).rfind("acthor.",0)==0);
  }
  assert(web::route_id(web::route_index(21,6))=="acthor.status_code");
  assert(web::route_id(web::route_index(31,6))=="acthor.oxolon_json");
  mqtt.routes_configured=false; mqtt.alpha_base="test/old";
  assert(!web::effective_route(mqtt,PV_TODAY).enabled && web::effective_route(mqtt,GRID).enabled);
  std::cout << "AlphaESS daily counters, midnight/gaps/restart, PV4, app balance, direction outputs and route migration passed\n";
}
