#include "modbus_proxy.h"
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>
#include <chrono>
using namespace esphome::alphaess_gateway;
int main(int argc,char **argv) {
  if (argc<3) return 2;
  proxy::Config config; config.host="127.0.0.1"; config.client_ip=argc>3?argv[3]:"127.0.0.1";
  config.upstream_port=uint16_t(std::atoi(argv[1])); config.listen_port=uint16_t(std::atoi(argv[2]));
  ::inet_pton(AF_INET,"127.0.0.1",&config.bind_ip);
  proxy::Server server(config); proxy::Fairness fairness;
  ::fcntl(STDIN_FILENO,F_SETFL,::fcntl(STDIN_FILENO,F_GETFL,0)|O_NONBLOCK);
  bool enabled=true,quit=false,announced=false; uint32_t generation=0,own=0;
  const bool internal=argc>4 && std::string(argv[4])=="internal";
  uint64_t next_internal=0;
  auto controls=[&]() { char c; while (::read(STDIN_FILENO,&c,1)==1) {
    if (c=='p') { enabled=false; ++generation; }
    if (c=='r') { enabled=true; ++generation; }
    if (c=='q') quit=true;
  }};
  const auto deadline=modbus::monotonic_ms()+15000;
  while (!quit && modbus::monotonic_ms()<deadline) {
    controls(); const auto current=generation;
    auto gate=[&]() { controls(); return enabled && !quit && generation==current; };
    const bool external=server.step(gate);
    if (!announced && server.stats().listening) { std::cout << "READY\n" << std::flush; announced=true; }
    const auto now=modbus::monotonic_ms();
    if (fairness.internal_turn(external,internal && now>=next_internal)) {
      const auto result=server.read_internal({0,85,0x21,2},now+1000,gate);
      if (result.state==modbus::TransportState::OK) ++own;
      next_internal=now+100;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
  }
  const auto s=server.stats();
  std::cout << "STATS " << s.accepted << ' ' << s.rejected << ' ' << s.forwarded << ' ' << s.blocked << ' ' << s.errors << ' ' << s.timeouts << ' ' << s.upstream_connections << ' ' << own << '\n';
}
