#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace esphome::alphaess_gateway::telemetry {
class DayEnergy {
 public:
  uint32_t day=0;
  double boiler=0, puffer=0;
  bool complete=false;
  void restore(uint32_t date, double b, double p) {
    if (date>=20200101 && date<=20991231 && std::isfinite(b) && std::isfinite(p) && b>=0 && p>=0 && b<=1000 && p<=1000) {
      day=date; boiler=b; puffer=p;
    }
    complete=false; previous_valid_=false;
  }
  void observe(uint64_t monotonic, int64_t wall, uint32_t date, unsigned since_midnight,
               double power, int relay, int boiler_relay, bool valid, unsigned max_gap_ms) {
    valid=valid && std::isfinite(power) && power>=0 && power<=11000 && (relay==0 || relay==1);
    const uint64_t elapsed=monotonic-last_mono_;
    const bool continuity=previous_valid_ && monotonic>=last_mono_ && elapsed<=max_gap_ms && wall>=last_wall_ &&
        std::abs(double(wall-last_wall_)-double(elapsed)/1000.0)<=2;
    if (!date) { complete=false; previous_valid_=false; return; }
    if (date!=day) {
      boiler=puffer=0;
      complete=day!=0 && continuity && valid && since_midnight<=elapsed/1000+1;
      day=date;
      if (complete) add_(since_midnight*1000.0);
    } else if (continuity) add_(double(elapsed));
    else if (previous_valid_ || last_mono_) complete=false;
    if (!valid) complete=false;
    previous_boiler_=valid && relay==boiler_relay ? power : 0;
    previous_puffer_=valid && relay!=boiler_relay ? power : 0;
    previous_valid_=valid; last_mono_=monotonic; last_wall_=wall;
  }
 private:
  void add_(double milliseconds) { boiler+=previous_boiler_*milliseconds/3600000000.0; puffer+=previous_puffer_*milliseconds/3600000000.0; }
  uint64_t last_mono_=0;
  int64_t last_wall_=0;
  double previous_boiler_=0,previous_puffer_=0;
  bool previous_valid_=false;
};
}  // namespace esphome::alphaess_gateway::telemetry
