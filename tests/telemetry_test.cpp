#include "alpha_profile.h"
#include "mqtt_output.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace esphome::alphaess_gateway;
int main() {
  using namespace telemetry;
  const auto near=[](double a,double b){return std::abs(a-b)<1e-8;};
  std::array<double,COUNT> values{};
  uint16_t grid[]{0xffff,0xfc18};
  auto valid=decode({0x21,2},grid,values);
  assert((valid&bit(GRID)) && values[GRID]==-1000 && values[RAW]==64536);
  uint16_t soc[]{625,257};
  valid=decode({0x102,2},soc,values);
  assert(near(values[SOC],62.5) && values[BAT_STATUS]==257 && (valid&bit(SOC)));
  soc[0]=1001; valid=decode({0x102,2},soc,values);
  assert(!(valid&bit(SOC)) && (valid&bit(BAT_STATUS))); // One bad value does not poison its neighbour.
  uint16_t battery[]{0,12345,0,23456,0,286,0xfc18};
  valid=decode({0x120,7},battery,values);
  assert(values[BAT_POWER]==-1000 && near(values[CHARGE_KWH],1234.5) && near(values[DISCHARGE_KWH],2345.6));
  // G3 system-PV is 0.01 kWh/bit; battery discharge/charge retain 0.1.
  uint16_t system_pv[]{0,420,0,0};
  decode({0x8d2,4},system_pv,values); assert(near(values[SYSTEM_PV_KWH],4.2));
  uint16_t inverter_pv[]{0,42};
  decode({0x43e,2},inverter_pv,values); assert(near(values[INV_PV_KWH],4.2));
  uint16_t bat_daily[]{0,15,0,21,0,0,0};
  decode({0x120,7},bat_daily,values); assert(near(values[CHARGE_KWH],1.5) && near(values[DISCHARGE_KWH],2.1));
  uint16_t counter[]{1,0,0,100};
  decode({0x10,4},counter,values);
  assert(near(values[EXPORT_KWH],655.36) && values[IMPORT_KWH]==1);
  counter[0]=counter[1]=0xffff; valid=decode({0x10,4},counter,values); assert(!(valid&bit(EXPORT_KWH)));
  values[GRID]=-1000; values[INV_POWER]=1500; values[PV1]=1000; values[PV2]=2000; values[PV3]=0; values[PV_METER]=400; values[BAT_POWER]=0;
  valid=bit(GRID)|bit(INV_POWER)|bit(PV1)|bit(PV2)|bit(PV3)|bit(PV_METER)|bit(BAT_POWER);
  auto derived=derive(values,valid,0); assert((derived&bit(PV_DC)) && !(derived&bit(HOUSE)) && !(derived&bit(PV_TOTAL)));
  derived=derive(values,valid,2); assert(values[HOUSE]==2400 && values[PV_TOTAL]==3400 && (derived&bit(HOUSE)));
  derived=derive(values,valid,3); assert(values[HOUSE]==1600 && values[PV_TOTAL]==2600 && (derived&bit(HOUSE)));
  derived=derive(values,valid&~bit(PV2),2); assert(!(derived&bit(PV_DC)) && !(derived&bit(PV_TOTAL)));
  DayEnergy energy;
  energy.observe(1000,100000,20261225,43200,3600,0,0,true,13000);
  energy.observe(11000,100010,20261225,43210,3600,0,0,true,13000);
  assert(std::abs(energy.boiler-.01)<1e-10 && !energy.complete);
  energy.observe(31000,100030,20261225,43230,3600,0,0,true,13000);
  assert(std::abs(energy.boiler-.01)<1e-10 && !energy.complete); // Never integrate a gap.
  energy.observe(41000,100040,20261225,86398,3600,1,0,true,13000);
  energy.observe(46000,100045,20261226,3,3600,1,0,true,13000);
  assert(energy.complete && energy.boiler==0 && std::abs(energy.puffer-.003)<1e-10);
  energy.observe(51000,100050,20261226,8,3600,1,0,false,13000); assert(!energy.complete);
  energy.restore(20261226,1,2); assert(!energy.complete && energy.boiler==1 && energy.puffer==2);
  energy.observe(100000,100100,20261226,58,3600,0,0,true,13000); assert(energy.boiler==1);
  energy.observe(105000,100000,20261226,63,3600,0,0,true,13000); assert(!energy.complete && energy.boiler==1); // Wall-clock jump.
  web::Mqtt mqtt; mqtt.enabled=true; mqtt.alpha_base="oxolon/L/30/alphaess"; mqtt.acthor_topic="oxolon/L/28/acthor"; mqtt.status_base="oxolon/L/30/gateway"; mqtt.host="broker.example";
  assert(web::validate_mqtt(mqtt).empty());
  auto invalid=mqtt; invalid.alpha_base="oxolon/#"; assert(!web::validate_mqtt(invalid).empty());
  invalid=mqtt; invalid.acthor_topic=mqtt.alpha_base+"/grid_power"; assert(!web::validate_mqtt(invalid).empty());
  std::array<double,COUNT> heater{}; heater[1]=0; heater[3]=3600;
  auto output=messages(mqtt,values,bit(GRID)|bit(SOC),heater,true,energy,"2026-12-26 12:00:00");
  assert(output.size()==3 && output[0].payload=="-1000");
  assert(output.back().payload.find("\"boiler_leistung\":3600")!=std::string::npos && output.back().payload.find("\"boiler_energie_heute\":1")!=std::string::npos);
  energy.complete=true;
  output=messages(mqtt,values,0,heater,true,energy,"2026-12-26 12:00:00");
  assert(output.size()==1 && output[0].payload.find("\"puffer_energie_heute\":2")!=std::string::npos);
  output=messages(mqtt,values,0,heater,true,energy,"2026-12-27 00:00:00"); assert(output.empty());
  output=messages(mqtt,values,0,heater,false,energy,"2026-12-26 12:00:00"); assert(output.empty());
  values[GRID]=std::numeric_limits<double>::quiet_NaN();
  output=messages(mqtt,values,bit(GRID),heater,true,energy,"bad timestamp"); assert(output.empty());
  assert(number(0)=="0" && number(20.4)=="20.4" && !timestamp("2026-12-26\"bad-data"));
  mqtt.routes_configured=true; mqtt.routes[GRID]={true,"test/grid"};
  mqtt.routes[COUNT+3]={true,"test/heater"};
  mqtt.routes[COUNT+8]={true,"test/day"};
  assert(web::validate_mqtt(mqtt).empty());
  values[GRID]=-50;
  output=messages(mqtt,values,bit(GRID),heater,true,energy,"2026-12-26 12:00:00",bit(3));
  assert(output.size()==3 && output[0].topic=="test/grid" && output[0].payload=="-50" && output[1].payload=="3600");
  energy.complete=false;
  output=messages(mqtt,values,0,heater,false,energy,"2026-12-26 12:00:00",bit(3));
  assert(output.size()==1 && output[0].topic=="test/heater");
  mqtt.routes[COUNT+3].topic="test/grid"; assert(!web::validate_mqtt(mqtt).empty());
  mqtt.routes[COUNT+3].topic=mqtt.status_base+"/availability"; assert(!web::validate_mqtt(mqtt).empty());
  mqtt.enabled=false; assert(messages(mqtt,values,bit(GRID),heater,true,energy,"2026-12-26 12:00:00",63).empty());
  assert(web::normalize_base("oxolon/L/28/acthor///")=="oxolon/L/28/acthor");
  mqtt.enabled=true; mqtt.acthor_base="oxolon/L/28/acthor";
  mqtt.routes[GRID]={true,"oxolon/L/30/alphaess/grid_power"};
  mqtt.routes[COUNT+3]={true,"custom/unit28/power"};
  mqtt.routes[COUNT+8]={false,""};
  assert(web::validate_mqtt(mqtt).empty());
  output=messages(mqtt,values,bit(GRID),heater,true,energy,"2026-12-26 12:00:00",bit(3));
  assert(output.size()==2 && output[0].topic=="oxolon/L/30/alphaess/grid_power" && output[1].topic=="custom/unit28/power");
  mqtt.acthor_base="oxolon/#"; assert(!web::validate_mqtt(mqtt).empty());
  // Exact HASS example: partial current day still carries all five numeric fields.
  web::Mqtt contract; contract.enabled=true; contract.routes_configured=true;
  contract.routes[web::ACTHOR_JSON_ROUTE]={true,"test/oxolon_json"};
  DayEnergy observed; observed.restore(20261226,.009,0);
  heater[1]=0; heater[3]=0;
  auto json=messages(contract,values,0,heater,true,observed,"2026-12-26 17:26:30");
  assert(json.size()==1 && json[0].payload=="{\"zeitstempel\":\"2026-12-26 17:26:30\",\"puffer_leistung\":0,\"boiler_leistung\":0,\"puffer_energie_heute\":0,\"boiler_energie_heute\":0.009}");
  heater[3]=3600;
  json=messages(contract,values,0,heater,true,observed,"2026-12-26 17:26:30");
  assert(json[0].payload.find("\"boiler_leistung\":3600")!=std::string::npos);
  heater[1]=1;
  json=messages(contract,values,0,heater,true,observed,"2026-12-26 17:26:30");
  assert(json[0].payload.find("\"puffer_leistung\":3600")!=std::string::npos);
  observed.puffer=std::numeric_limits<double>::quiet_NaN();
  assert(messages(contract,values,0,heater,true,observed,"2026-12-26 17:26:30").empty());
  observed.puffer=0; observed.day=20261225;
  assert(messages(contract,values,0,heater,true,observed,"2026-12-26 17:26:30").empty());
  // Network/PV portions remain independent; existing JSON exports TOTAL energy.
  SupplyEnergy supply; DayEnergy total;
  for(unsigned n=0;n<3;++n) {
    const uint64_t ms=1000+n*10000; const int64_t wall=1800000000+n*10;
    total.observe(ms,wall,20261230,100+n*10,6000,0,0,true,23000);
    supply.solar.observe(ms,wall,20261230,100+n*10,2000,0,0,true,23000);
    supply.grid.observe(ms,wall,20261230,100+n*10,4000,0,0,true,23000);
  }
  assert(near(total.boiler,1.0/30) && near(total.boiler,supply.solar.boiler+supply.grid.boiler));
  assert(total.puffer==0 && supply.grid.puffer==0 && supply.solar.known);
  auto saved_supply=supply.checkpoint(); SupplyEnergy reboot;
  assert(reboot.restore(saved_supply) && near(reboot.grid.boiler,supply.grid.boiler) && !reboot.grid.complete);
  saved_supply.boiler_solar=-1; assert(!reboot.restore(saved_supply));
  saved_supply=supply.checkpoint(); saved_supply.magic=0; assert(!reboot.restore(saved_supply));
  DayEnergy unknown; unknown.observe(1000,1800000000,20261230,100,0,0,0,false,23000); assert(!unknown.known);
  contract.boiler_relay=0; heater[1]=0; heater[3]=6000;
  auto total_json=messages(contract,values,0,heater,true,total,"2026-12-30 10:34:25");
  assert(total_json.size()==1 && total_json[0].payload.find("\"boiler_energie_heute\":0.033")!=std::string::npos);
  assert(total_json[0].payload.find("solar")==std::string::npos && total_json[0].payload.find("grid")==std::string::npos);
  assert(total_json[0].payload.find("\"boiler_leistung\":6000")!=std::string::npos);
  // Existing JSON stays at ID/index 42; four opt-in source routes append after it.
  static_assert(web::ACTHOR_JSON_ROUTE==42 && web::SCHEMA7_ROUTE_COUNT==43 && web::ROUTE_COUNT==47);
  for(unsigned n=43;n<47;++n) assert(!contract.routes[n].enabled && contract.routes[n].topic.empty());
  DayEnergy all_sources; all_sources.restore(20261230,1,2);
  SupplyEnergy source_parts; source_parts.solar.restore(20261230,.25,.5); source_parts.grid.restore(20261230,.75,1.5);
  for(unsigned n=43;n<47;++n) contract.routes[n]={true,"source/"+std::to_string(n)};
  auto parts=messages(contract,values,0,heater,true,all_sources,"2026-12-30 12:00:00",63,0,&source_parts);
  assert(parts.size()==1 && parts[0].topic=="test/oxolon_json"); // Partial source days are not exported.
  source_parts.solar.complete=source_parts.grid.complete=true;
  parts=messages(contract,values,0,heater,true,all_sources,"2026-12-30 12:00:00",63,0,&source_parts);
  assert(parts.size()==5 && parts[1].payload=="0.25" && parts[2].payload=="0.75" && parts[3].payload=="0.5" && parts[4].payload=="1.5");
  assert(parts[0].payload.find("\"boiler_energie_heute\":1")!=std::string::npos && parts[0].payload.find("\"puffer_energie_heute\":2")!=std::string::npos);
  source_parts.grid.boiler=0;
  parts=messages(contract,values,0,heater,true,all_sources,"2026-12-30 12:00:00",63,0,&source_parts);assert(parts[2].payload=="0");
  parts=messages(contract,values,0,heater,true,all_sources,"2026-12-30 12:00:00",31,0,&source_parts);assert(parts.size()==3); // Grid field stale.
  assert(messages(contract,values,0,heater,true,all_sources,"2026-12-31 00:00:00",63,0,&source_parts).empty());
  assert(messages(contract,values,0,heater,false,all_sources,"2026-12-30 12:00:00",63,0,&source_parts).empty());
  source_parts.grid.known=false;
  assert(messages(contract,values,0,heater,true,all_sources,"2026-12-30 12:00:00",63,0,&source_parts).size()==3);
  contract.enabled=false;
  assert(messages(contract,values,0,heater,true,all_sources,"2026-12-30 12:00:00",63,0,&source_parts).empty());
  std::cout << "AlphaESS decoding, per-field validity, PV role, day boundaries/gaps/restart and Oxolon MQTT messages passed\n";
}
