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
  std::array<double,5> input{100,200,30,40,50};
  AlphaDayEnergy e;
  e.observe(1000,1800000000,20261227,36000,input,31,13000);
  assert(e.known==63 && !e.complete && e.values[0]==0 && e.values[5]==0);
  input[0]+=.02; input[1]+=.03;
  e.observe(11000,1800000010,20261227,36010,input,31,13000);
  assert(near(e.values[0],.02) && near(e.values[1],.03) && near(e.values[5],.05));
  input[0]+=.1;
  e.observe(31000,1800000030,20261227,36030,input,31,13000);
  assert(near(e.values[0],.12) && near(e.values[5],.15)); // Counters bridge same-day gaps, including the house balance.
  auto saved=e.checkpoint(123);
  AlphaDayEnergy restored;
  assert(!restored.restore(saved,124));
  assert(restored.restore(saved,123));
  input[0]+=.2;
  restored.observe(1000,1800000100,20261227,36100,input,31,13000);
  assert(near(restored.values[0],.32) && near(restored.values[5],.35));
  auto broken=saved; broken.energy[0]=std::numeric_limits<double>::quiet_NaN();
  assert(!restored.restore(broken,123));

  AlphaDayEnergy boundary;
  boundary.observe(1000,1800000000,20261227,86398,input,31,13000);
  input[0]+=.1;
  boundary.observe(6000,1800000005,20261228,3,input,31,13000);
  assert(boundary.complete==63 && near(boundary.values[0],.06) && near(boundary.values[5],.06));
  saved=boundary.checkpoint(123);
  assert(restored.restore(saved,123) && restored.complete==63); // Every term is now a restart-safe counter delta.
  input[1]+=.2;
  restored.observe(1000,1800000100,20261228,98,input,31,13000);
  assert(near(restored.values[1],.2) && near(restored.values[5],.26) && restored.complete==63);
  input[0]=1;
  restored.observe(2000,1800000101,20261228,99,input,31,13000);
  assert(!(restored.complete&1U) && !(restored.complete&32U) && near(restored.values[0],.06));
  restored.observe(3000,1800000102,20261228,100,input,0,13000);
  input[2]=std::numeric_limits<double>::quiet_NaN();
  restored.observe(4000,1800000103,20261228,101,input,31,13000);
  assert(std::isfinite(restored.values[2]));
  restored.observe(5000,1800000104,0,0,input,0,13000); assert(!restored.complete);
  restored.observe(6000,1800000105,20261229,1,input,31,13000); assert(!restored.complete);

  // Real screenshot: legacy PV 42 -> 4.2, battery already 2.1, house 15.6.
  AlphaEnergyDisk legacy; legacy.magic=0x41454431; legacy.signature=123;
  legacy.day=20261228; legacy.known=63; legacy.complete=0;
  legacy.energy={42,10.8,0,1.5,2.1,16.104};
  legacy.counters={153867.4,2936.4,4513.2,2362.1,2416.2}; legacy.wall=1800000100;
  assert(restored.restore(legacy,123));
  assert(near(restored.values[0],4.2) && near(restored.values[4],2.1) && near(restored.values[5],15.6));
  auto v2=restored.checkpoint(123); assert(v2.magic==0x41454432 && near(v2.counters[0],15386.74));
  assert(restored.restore(v2,123) && near(restored.values[0],4.2)); // No second division on a second boot.
  std::array<double,5> corrected{15386.76,2936.43,4513.2,2362.1,2416.3};
  restored.observe(1000,1800000110,20261228,110,corrected,31,13000);
  assert(near(restored.values[0],4.22) && near(restored.values[4],2.2) && near(restored.values[5],15.75));
  AlphaDayEnergy missing;
  missing.observe(1000,1800000000,20261228,100,corrected,15,13000);
  assert(!(missing.known&32U)); // A missing counter cannot become a zero contribution.
  corrected[3]+=.2;
  missing.observe(2000,1800000001,20261228,101,corrected,31,13000);
  assert(!(missing.known&32U)); // Negative partial balance stays unknown, not clamped to fake zero.

  std::array<double,COUNT> values{};
  values[PV1]=103; values[PV2]=242; values[PV3]=246; values[PV4]=0; values[PV_METER]=175;
  values[GRID]=794; values[INV_POWER]=561; values[BAT_POWER]=-29;
  auto valid=bit(PV1)|bit(PV2)|bit(PV3)|bit(PV4)|bit(PV_METER)|bit(GRID)|bit(INV_POWER)|bit(BAT_POWER);
  valid=derive(values,valid,2);
  assert(values[PV_DC]==591 && values[PV_TOTAL]==766 && values[HOUSE]==1531);
  values[INV_POWER]=99999;
  assert(derive(values,valid,2)&bit(HOUSE)); assert(values[HOUSE]==1531); // Inverter diagnostic is not an extra source.
  assert((derived_inputs(HOUSE,2,true)&(bit(PV4)|bit(BAT_POWER)|bit(GRID)))==(bit(PV4)|bit(BAT_POWER)|bit(GRID)));
  assert(!(derived_inputs(HOUSE,2,true)&bit(INV_POWER)));
  values[PV1]=values[PV2]=values[PV3]=values[PV4]=values[PV_METER]=values[BAT_POWER]=0;
  values[GRID]=2132; values[INV_POWER]=68;
  assert(derive(values,valid,2)&bit(HOUSE)); assert(values[HOUSE]==2132);
  values[PV1]=103; values[PV2]=242; values[PV3]=246; values[PV_METER]=175; values[GRID]=794; values[BAT_POWER]=-29;
  valid=derive(values,valid,2);
  assert(values[GRID_IMPORT_POWER]==794 && values[GRID_EXPORT_POWER]==0 && values[BAT_CHARGE_POWER]==29 && values[BAT_DISCHARGE_POWER]==0);
  assert(!(derive(values,valid&~bit(PV4),2,true)&bit(PV_DC)));
  assert(derived_inputs(PV_DC,2,true)&bit(PV4));
  assert(derived_inputs(PV_TOTAL,2,true)&bit(PV_METER));
  assert(!(derived_inputs(PV_DC,2,false)&bit(PV_METER)));
  assert(derived_inputs(GRID_IMPORT_POWER,2,true)==bit(GRID));
  assert(derived_inputs(BAT_CHARGE_POWER,2,true)==bit(BAT_POWER));
  uint16_t pv4[]{0,0}; assert(decode({0x42b,2},pv4,values)==bit(PV4));
  pv4[0]=pv4[1]=0xffff; assert(!decode({0x42b,2},pv4,values));
  // Import/export, charging/discharging and missing inputs use the same flow boundary.
  values.fill(0); values[PV1]=1000; values[GRID]=-500;
  const uint32_t core=bit(GRID)|bit(BAT_POWER)|bit(PV1)|bit(PV2)|bit(PV3);
  assert(derive(values,core,1)&bit(HOUSE)); assert(values[HOUSE]==500);
  values[BAT_POWER]=-250; derive(values,core,1); assert(values[HOUSE]==250);
  values[BAT_POWER]=250; derive(values,core,1); assert(values[HOUSE]==750);
  assert(!(derive(values,core&~bit(BAT_POWER),1)&bit(HOUSE)));
  assert(!(derive(values,core&~bit(PV1),1)&bit(HOUSE)));

  static_assert(COUNT==32 && HOUSE_TODAY==31,"Check the high validity bit and route migration");
  assert(bit(HOUSE_TODAY)==0x80000000U);
  web::Mqtt mqtt; mqtt.enabled=true; mqtt.routes_configured=true;
  mqtt.routes[HOUSE_TODAY]={true,"test/house/today"}; values[HOUSE_TODAY]=0;
  DayEnergy heater; std::array<double,COUNT> ac{};
  auto output=messages(mqtt,values,bit(HOUSE_TODAY),ac,false,heater,"2026-12-27 12:00:00",0,20261227);
  assert(output.size()==1 && output[0].payload=="0");
  assert(messages(mqtt,values,bit(HOUSE_TODAY),ac,false,heater,"2026-12-28 00:00:00",0,20261227).empty());
  assert(messages(mqtt,values,0,ac,false,heater,"2026-12-27 12:00:00").empty());
  assert(web::route_count(6)==32 && web::route_count(7)==43 && web::route_count(8)==47);
  for(unsigned n=0;n<32;++n) {
    const unsigned mapped=web::route_index(n,6);
    if(n<21) assert(mapped==n); else assert(web::route_id(mapped).rfind("acthor.",0)==0);
  }
  assert(web::route_id(web::route_index(21,6))=="acthor.status_code");
  assert(web::route_id(web::route_index(31,6))=="acthor.oxolon_json");
  mqtt.routes[PV_TODAY]={true,"unchanged/pv/today"};
  mqtt.routes[DISCHARGE_TODAY]={true,"unchanged/discharge/today"};
  values[PV_TODAY]=4.2; values[DISCHARGE_TODAY]=2.1; values[HOUSE_TODAY]=15.6;
  const uint32_t daily=bit(PV_TODAY)|bit(DISCHARGE_TODAY)|bit(HOUSE_TODAY);
  output=messages(mqtt,values,daily,ac,false,heater,"2026-12-28 17:35:14",0,20261228);
  assert(output.size()==3 && output[0].topic=="unchanged/pv/today" && output[0].payload=="4.2");
  assert(output[1].topic=="unchanged/discharge/today" && output[1].payload=="2.1");
  assert(output[2].topic=="test/house/today" && output[2].payload=="15.6");
  mqtt.enabled=false;
  assert(messages(mqtt,values,daily,ac,false,heater,"2026-12-28 17:35:14",0,20261228).empty());
  mqtt.enabled=true;
  for(unsigned n: {unsigned(PV_TODAY),unsigned(DISCHARGE_TODAY),unsigned(HOUSE_TODAY)}) mqtt.routes[n].enabled=false;
  assert(messages(mqtt,values,daily,ac,false,heater,"2026-12-28 17:35:14",0,20261228).empty());
  mqtt.routes_configured=false; mqtt.alpha_base="test/old";
  assert(!web::effective_route(mqtt,PV_TODAY).enabled && web::effective_route(mqtt,GRID).enabled);
  std::cout << "AlphaESS daily counters, midnight/gaps/restart, PV4, app balance, direction outputs and route migration passed\n";
}
