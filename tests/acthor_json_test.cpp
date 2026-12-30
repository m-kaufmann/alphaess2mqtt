#include "acthor_json.h"
#include <cassert>
#include <iostream>
using esphome::alphaess_gateway::acthor::decode_http;
int main() {
  const std::string body=R"({"device":"ACTHOR","acthor9s":2,"ps_state":7,"rel1_out":"0111","schicht_flag":0,"load_state":"1:1 2:1 3:1","power_ac9":1240,"power_solar_ac9":1000,"power_grid_ac9":240})";
  const auto recorded=decode_http(R"({"device":"ACTHOR","acthor9s":2,"ps_state":9,"rel1_out":"0111","schicht_flag":0,"load_state":"1:1 2:1 3:1","power_ac9":5908,"power_solar_ac9":0,"power_grid_ac9":5908})");
  assert(recorded.valid==63 && recorded.values[1]==0 && recorded.values[3]==5908);
  auto decoded=decode_http(body);
  assert(decoded.identity && decoded.valid==63 && decoded.values[0]==7 && decoded.values[1]==0 && decoded.values[2]==7);
  assert(decoded.values[3]==1240 && decoded.values[4]==1000 && decoded.values[5]==240);
  for (const auto &invalid:{std::string(),std::string("[]"),body+"garbage",body.substr(0,body.size()-1),std::string(8193,' '),std::string("null"),std::string("{invalid}")}) assert(!decode_http(invalid).valid);
  auto change=[&](const std::string &from,const std::string &to) { auto next=body; next.replace(next.find(from),from.size(),to); return decode_http(next); };
  assert(change("ACTHOR","OTHER").valid==0);
  assert(change("\"acthor9s\":2","\"acthor9s\":false").valid==0);
  assert(change("\"acthor9s\":2","\"acthor9s\":0").valid==0);
  assert(change("\"acthor9s\":2","\"acthor9s\":1").valid==63);
  for (const auto *invalid:{"null","\"0\"","false","-1","18001","1.5","{}","[]"}) {
    auto next=change("\"power_ac9\":1240",std::string("\"power_ac9\":")+invalid);
    assert(next.valid==55 && next.values[3]==0);
  }
  assert(change("\"power_ac9\":1240","\"unused\":1240").valid==55);
  assert(change("\"power_ac9\":1240","\"power_ac9\":0").valid==7);
  assert(change("\"power_grid_ac9\":240","\"power_grid_ac9\":null").valid==31);
  assert(change("\"schicht_flag\":0","\"schicht_flag\":1").values[1]==1);
  for(const char *bad:{"null","\"0\"","false","2","-1","0.5"})
    assert(change("\"schicht_flag\":0",std::string("\"schicht_flag\":")+bad).valid==61);
  assert(change("schicht_flag","missing_flag").valid==61); // No guessing from rel1_out.
  assert(change("0111","0001").values[1]==0);
  assert(change("0111","1111").values[1]==0);
  assert(change("1:1 2:1 3:1","1:0 2:1 3:0").values[2]==2);
  assert(change("1:1 2:1 3:1","unexpected!").valid==59);
  assert(decode_http(body+" \r\n\t").valid==63);
  const auto zero=decode_http(R"({"device":"ACTHOR","acthor9s":2,"power_ac9":0,"power_solar_ac9":0,"power_grid_ac9":0})");
  assert(zero.valid==56 && zero.values[3]==0);
  std::cout<<"AC-THOR JSON identity, types, null/zero, partial validity, 9s relay/load and power balance passed\n";
}
