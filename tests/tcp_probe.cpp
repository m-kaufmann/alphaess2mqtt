#include "modbus_tcp.h"
#include <cstdlib>
#include <iostream>
using namespace esphome::alphaess_gateway::modbus;
int main(int argc, char **argv) {
  if (argc != 3) return 2;
  const auto started = monotonic_ms();
  const auto result = read_holding("127.0.0.1", uint16_t(std::strtoul(argv[1],nullptr,10)),
      {0x1234,85,0x22,3}, started + std::strtoul(argv[2],nullptr,10));
  std::cout << int(result.state) << ' ' << result.words[0] << ' '
            << result.words[2] << ' ' << int(result.exception) << ' '
            << monotonic_ms() - started << '\n';
}
