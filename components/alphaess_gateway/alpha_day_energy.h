#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

namespace esphome::alphaess_gateway::telemetry {
// Five cumulative PV/import/export/charge/discharge counters in kWh.
// Household energy is their observed balance; no missing history is invented.
struct AlphaEnergyDisk {
  uint32_t magic=0x41454432, signature=0, day=0, known=0, complete=0;
  std::array<double,6> energy{};
  std::array<double,5> counters{};
  int64_t wall=0;
};
inline uint32_t energy_source_signature(const std::string &source) {
  uint32_t result=2166136261U;
  for (const unsigned char c:source) { result^=c; result*=16777619U; }
  return result;
}
class AlphaDayEnergy {
 public:
  uint32_t day=0, known=0, complete=0;
  std::array<double,6> values{};
  bool restore(const AlphaEnergyDisk &saved,uint32_t signature) {
    if ((saved.magic!=0x41454431 && saved.magic!=0x41454432) || saved.signature!=signature || saved.day<20200101 || saved.day>20991231 ||
        (saved.known&~63U) || (saved.complete&~saved.known) || saved.wall<1700000000) return false;
    for (double v:saved.energy) if (!std::isfinite(v) || v<0 || v>1000) return false;
    for (double v:saved.counters) if (!std::isfinite(v) || v<0 || v>1e9) return false;
    day=saved.day; known=saved.known&31U; complete=saved.complete&31U; values=saved.energy;
    previous_=saved.counters;
    if (saved.magic==0x41454431) {
      // 0.1.7/0.1.8 used ten times the G3 system-PV counter scale.
      // Migrate BOTH delta and baseline; all other counter scales stay intact.
      values[0]*=.1; previous_[0]*=.1;
    }
    counter_known_=known; last_wall_=saved.wall; have_tick_=false;
    balance_();  // Replace old sampled house energy; never mix the two methods.
    return true;
  }
  AlphaEnergyDisk checkpoint(uint32_t signature) const {
    AlphaEnergyDisk saved; saved.signature=signature; saved.day=day; saved.known=known;
    saved.complete=complete; saved.energy=values; saved.counters=previous_; saved.wall=last_wall_;
    return saved;
  }
  void observe(uint64_t mono,int64_t wall,uint32_t date,unsigned since_midnight,
               const std::array<double,5> &input,uint32_t fresh,unsigned max_gap_ms) {
    if (!date || wall<1700000000) { complete=0; have_tick_=false; return; }
    for (unsigned n=0;n<5;++n)
      if (!std::isfinite(input[n]) || input[n]<0 || input[n]>1e9) fresh&=~(1U<<n);
    const uint64_t elapsed=mono-last_mono_;
    const bool continuity=have_tick_ && mono>=last_mono_ && elapsed<=max_gap_ms && wall>=last_wall_ &&
        std::abs(double(wall-last_wall_)-double(elapsed)/1000.0)<=2;
    const bool changed=date!=day;
    const bool boundary=changed && day && continuity && since_midnight*1000ULL<=elapsed+1000U;
    if (changed) { day=date; known=complete=0; values.fill(0); }
    else if (wall<last_wall_) complete=0;
    for (unsigned n=0;n<5;++n) {
      const uint32_t bit=1U<<n;
      if (!(fresh&bit)) { if (changed) counter_known_&=~bit; continue; }
      if (counter_known_&bit) {
        const double delta=input[n]-previous_[n];
        if (delta>=0 && delta<=1000) {
          if (!changed) values[n]+=delta;
          else if (boundary) {
            // Samples straddling midnight: allocate only the observed new-day portion.
            values[n]=elapsed ? delta*std::min(1.0,double(since_midnight)*1000.0/double(elapsed)) : 0;
            complete|=bit;
          }
        } else complete&=~bit;  // A reset is never interpreted as energy generation.
      }
      known|=bit; counter_known_|=bit; previous_[n]=input[n];
    }
    for (unsigned n=0;n<5;++n) if (!std::isfinite(values[n]) || values[n]<0 || values[n]>1000) {
      known&=~(1U<<n); complete&=~(1U<<n); values[n]=0;
    }
    balance_();
    last_mono_=mono; last_wall_=wall; have_tick_=true;
  }
 private:
  std::array<double,5> previous_{};
  uint32_t counter_known_=0;
  uint64_t last_mono_=0;
  int64_t last_wall_=0;
  bool have_tick_=false;
  void balance_() {
    known&=31U; complete&=31U; values[5]=0;
    if ((known&31U)!=31U) return;
    const double balance=values[0]+values[1]+values[4]-values[2]-values[3];
    if (!std::isfinite(balance) || balance < -1e-8 || balance>1000) return;
    values[5]=std::max(0.0,balance); known|=32U;
    if ((complete&31U)==31U) complete|=32U;
  }
};
}  // namespace esphome::alphaess_gateway::telemetry
