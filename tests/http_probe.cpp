#include "acthor_http.h"
#include <iostream>
int main(int argc,char **argv) {
  if (argc!=3) return 2;
  using namespace esphome::alphaess_gateway;
  const auto start=modbus::monotonic_ms();
  const auto result=acthor::read_http("127.0.0.1",uint16_t(std::stoul(argv[1])),start+std::stoul(argv[2]));
  std::cout<<int(result.state)<<' '<<result.status<<' '<<modbus::monotonic_ms()-start<<'\n'<<result.body;
}
