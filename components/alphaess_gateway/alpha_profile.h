#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace esphome::alphaess_gateway::telemetry {
enum Field : unsigned {
  RAW, GRID, IMPORT_KWH, EXPORT_KWH, SOC, BAT_STATUS, BAT_POWER, CHARGE_KWH,
  DISCHARGE_KWH, INV_POWER, PV1, PV2, PV3, PV_METER, INV_PV_KWH, INV_MODE,
  SYSTEM_PV_KWH, SYSTEM_FAULT, PV_DC, PV_TOTAL, HOUSE, PV4,
  GRID_IMPORT_POWER, GRID_EXPORT_POWER, BAT_CHARGE_POWER, BAT_DISCHARGE_POWER,
  PV_TODAY, IMPORT_TODAY, EXPORT_TODAY, CHARGE_TODAY, DISCHARGE_TODAY, HOUSE_TODAY, COUNT
};
constexpr std::array<const char *, COUNT> NAMES{
  "grid_register_raw", "grid_power", "grid_import_energy", "grid_export_energy",
  "battery_soc", "battery_status", "battery_power", "battery_charge_energy",
  "battery_discharge_energy", "inverter_power", "pv1_power", "pv2_power", "pv3_power",
  "pv_meter_power", "inverter_pv_energy", "inverter_mode", "system_pv_energy",
  "system_fault", "pv_dc_power", "pv_total_power", "house_power", "pv4_power",
  "grid_import_power", "grid_export_power", "battery_charge_power", "battery_discharge_power",
  "pv_energy_today", "grid_import_energy_today", "grid_export_energy_today",
  "battery_charge_energy_today", "battery_discharge_energy_today", "house_energy_today"
};
static_assert(COUNT<=32,"Telemetry validity mask exhausted");
constexpr unsigned LEGACY_ALPHA_COUNT=21;
constexpr std::array<unsigned,6> DAY_FIELDS{PV_TODAY,IMPORT_TODAY,EXPORT_TODAY,CHARGE_TODAY,DISCHARGE_TODAY,HOUSE_TODAY};
constexpr std::array<unsigned,5> DAY_INPUTS{SYSTEM_PV_KWH,IMPORT_KWH,EXPORT_KWH,CHARGE_KWH,DISCHARGE_KWH};
enum class Type { U16, I16, U32, I32 };
struct Register { Field field; uint16_t address; Type type; double scale, minimum, maximum; };
constexpr std::array<Register, 19> REGISTERS{{
  {RAW,0x22,Type::U16,1,0,65535}, {GRID,0x21,Type::I32,1,-1000000,1000000},
  {IMPORT_KWH,0x12,Type::U32,.01,0,42949672.94}, {EXPORT_KWH,0x10,Type::U32,.01,0,42949672.94},
  {SOC,0x102,Type::U16,.1,0,100}, {BAT_STATUS,0x103,Type::U16,1,0,65534},
  {BAT_POWER,0x126,Type::I16,1,-32768,32767}, {CHARGE_KWH,0x120,Type::U32,.1,0,429496729.4},
  {DISCHARGE_KWH,0x122,Type::U32,.1,0,429496729.4}, {INV_POWER,0x40c,Type::I32,1,-100000,100000},
  {PV1,0x41f,Type::U32,1,0,100000}, {PV2,0x423,Type::U32,1,0,100000},
  {PV3,0x427,Type::U32,1,0,100000}, {PV_METER,0xa1,Type::I32,1,-1000000,1000000},
  {INV_PV_KWH,0x43e,Type::U32,.1,0,429496729.4}, {INV_MODE,0x440,Type::U16,1,0,65534},
  {PV4,0x42b,Type::U32,1,0,100000}, {SYSTEM_PV_KWH,0x8d2,Type::U32,.01,0,42949672.94}, {SYSTEM_FAULT,0x8d4,Type::U32,1,0,4294967295.0}
}};
struct Group { uint16_t address, quantity; bool optional=false; };
constexpr std::array<Group, 12> GROUPS{{{0x21,2},{0x102,2},{0x120,7},{0x41f,2},{0x423,2},
  {0x427,2},{0x40c,2},{0xa1,2},{0x10,4},{0x43e,3},{0x8d2,4},{0x42b,2,true}}};
constexpr uint32_t bit(unsigned n) { return uint32_t(1) << n; }
inline bool counter(unsigned n) {
  return n==IMPORT_KWH || n==EXPORT_KWH || n==CHARGE_KWH || n==DISCHARGE_KWH || n==INV_PV_KWH || n==SYSTEM_PV_KWH;
}
inline unsigned width(Type type) { return type==Type::U32 || type==Type::I32 ? 2 : 1; }
inline uint32_t fields(const Group &group) {
  uint32_t result=0;
  for (const auto &r : REGISTERS)
    if (r.address>=group.address && uint32_t(r.address)+width(r.type)<=uint32_t(group.address)+group.quantity) result|=bit(r.field);
  return result;
}
inline uint32_t decode(const Group &group, const uint16_t *words, std::array<double, COUNT> &values) {
  uint32_t result=0;
  for (const auto &r : REGISTERS) {
    if (!(fields(group)&bit(r.field))) continue;
    const unsigned offset=r.address-group.address;
    const uint32_t raw=width(r.type)==2 ? (uint32_t(words[offset])<<16)|words[offset+1] : words[offset];
    // Arithmetic sign extension avoids implementation-defined unsigned-to-signed casts.
    double value=raw;
    if (r.type==Type::I16 && raw>=0x8000U) value-=65536.0;
    if (r.type==Type::I32 && raw>=0x80000000U) value-=4294967296.0;
    value*=r.scale;
    if (value<r.minimum || value>r.maximum || (counter(r.field)&&raw==0xffffffffU)) continue;
    values[r.field]=value; result|=bit(r.field);
  }
  return result;
}
inline uint32_t derived_inputs(unsigned field,uint8_t meter_mode,bool pv4) {
  const uint32_t dc=bit(PV1)|bit(PV2)|bit(PV3)|(pv4?bit(PV4):0U);
  const uint32_t external=meter_mode>=2 ? bit(PV_METER) : 0U;
  if(field==PV_DC) return dc;
  if(field==PV_TOTAL) return dc|external;
  if(field==HOUSE) return dc|bit(GRID)|bit(BAT_POWER)|external;
  if(field==GRID_IMPORT_POWER || field==GRID_EXPORT_POWER) return bit(GRID);
  if(field==BAT_CHARGE_POWER || field==BAT_DISCHARGE_POWER) return bit(BAT_POWER);
  return 0;
}
inline uint32_t derive(std::array<double, COUNT> &v, uint32_t valid, uint8_t meter_mode, bool pv4_expected=false) {
  valid&=(bit(PV_DC)-1U)|bit(PV4);  // Recompute derived validity; never reuse an earlier sum.
  const uint32_t dc=bit(PV1)|bit(PV2)|bit(PV3);
  if ((valid&dc)==dc && (!pv4_expected || (valid&bit(PV4)))) { v[PV_DC]=v[PV1]+v[PV2]+v[PV3]+((valid&bit(PV4))?v[PV4]:0); valid|=bit(PV_DC); }
  const bool meter_ok=meter_mode==1 || ((meter_mode==2 || meter_mode==3) && (valid&bit(PV_METER)));
  const double external=meter_mode==1 ? 0 : v[PV_METER]*(meter_mode==3 ? -1 : 1);
  if (meter_ok && (valid&bit(PV_DC))) { v[PV_TOTAL]=v[PV_DC]+external; if (v[PV_TOTAL]>=0) valid|=bit(PV_TOTAL); }
  if (meter_ok && (valid&(bit(GRID)|bit(BAT_POWER)|bit(PV_DC)))==(bit(GRID)|bit(BAT_POWER)|bit(PV_DC))) {
    // Same flow boundary as the app: PV + grid import + battery discharge.
    // The inverter register remains a separate diagnostic, never an offset.
    v[HOUSE]=v[GRID]+v[PV_DC]+v[BAT_POWER]+external;
    if (v[HOUSE]>=0 && v[HOUSE]<=1000000) valid|=bit(HOUSE);
  }
  if (valid&bit(GRID)) {
    v[GRID_IMPORT_POWER]=std::max(0.0,v[GRID]); v[GRID_EXPORT_POWER]=std::max(0.0,-v[GRID]);
    valid|=bit(GRID_IMPORT_POWER)|bit(GRID_EXPORT_POWER);
  }
  if (valid&bit(BAT_POWER)) {
    v[BAT_CHARGE_POWER]=std::max(0.0,-v[BAT_POWER]); v[BAT_DISCHARGE_POWER]=std::max(0.0,v[BAT_POWER]);
    valid|=bit(BAT_CHARGE_POWER)|bit(BAT_DISCHARGE_POWER);
  }
  return valid;
}
}  // namespace esphome::alphaess_gateway::telemetry
