#include "modbus_proxy.h"
#include "web_config.h"
#include <cassert>
#include <iostream>
using namespace esphome::alphaess_gateway;
int main() {
  std::array<uint8_t,12> request{};
  assert(modbus::request({123,85,0x22,1},request));
  auto d=proxy::inspect(request.data(),request.size(),85);
  assert(!d.malformed && !d.exception && d.read.transaction==123 && d.read.address==0x22);
  for (unsigned fc=0;fc<=255;++fc) if (fc!=3) {
    request[7]=fc; d=proxy::inspect(request.data(),request.size(),85);
    assert(d.exception==1 && !d.malformed);
  }
  request[7]=3; request[11]=0; assert(proxy::inspect(request.data(),12,85).exception==3);
  request[11]=126; assert(proxy::inspect(request.data(),12,85).exception==3);
  request[11]=2; request[8]=request[9]=255; assert(proxy::inspect(request.data(),12,85).exception==3);
  request[11]=1; request[6]=1; assert(proxy::inspect(request.data(),12,85).exception==0x0b);
  request[2]=1; assert(proxy::inspect(request.data(),12,85).malformed);
  assert(proxy::inspect(request.data(),7,85).malformed);
  proxy::Fairness fairness;
  assert(!fairness.internal_turn(true,true)); assert(fairness.internal_turn(true,true));
  assert(fairness.internal_turn(false,true)); assert(!fairness.internal_turn(true,false));
  web::Config config; assert(web::validate(config).empty());
  config.proxy.enabled=true; assert(!web::validate(config).empty());
  config.endpoints[0].host="192.0.2.10"; config.endpoints[1].host="192.0.2.20"; config.proxy.client_ip="192.0.2.20";
  assert(web::validate(config).empty());
  config.endpoints[0].via_proxy=true; assert(!web::validate(config).empty()); config.endpoints[0].via_proxy=false;
  assert(!web::validate_proxy(config,"192.0.2.10").empty());
  config.proxy.port=80; assert(!web::validate(config).empty()); config.proxy.port=502;
  for (const char *host:{"0.0.0.0","127.0.0.1","224.0.0.1","192.168.4.1","192.0.2.20"}) {
    config.endpoints[0].host=host; assert(!web::validate(config).empty());
  }
  proxy::Config c; c.host="192.0.2.10"; c.client_ip="192.0.2.20";
  proxy::Server server(c); assert(server.safe_upstream());
  in_addr own{}; ::inet_pton(AF_INET,c.host.c_str(),&own); server.set_self_ip(own.s_addr); assert(!server.safe_upstream());
  std::cout << "Proxy FC03-only whitelist, frame bounds, fairness and loop/configuration guards passed\n";
}
