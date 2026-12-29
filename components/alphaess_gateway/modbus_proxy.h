#pragma once
#include "modbus_tcp.h"
#include <algorithm>
#include <array>
#include <string>

namespace esphome::alphaess_gateway::proxy {
constexpr uint32_t FRAME_MS=1000, REQUEST_MS=3000, IDLE_MS=1500, UPSTREAM_MS=1000;
struct Config {
  std::string host,client_ip;
  uint16_t upstream_port=502,listen_port=502;
  uint8_t unit=85;
  uint32_t bind_ip=0;  // Network order. ESP: current station address, never the setup AP.
};
struct Stats {
  uint32_t listening=0,clients=0,accepted=0,rejected=0,requests=0,forwarded=0,
      blocked=0,errors=0,timeouts=0,upstream_connections=0,last_duration_ms=0;
};
struct Decision { modbus::Read read{}; uint8_t exception=0; bool malformed=false; };
class Fairness {
 public:
  bool internal_turn(bool external_serviced,bool pending) {
    if (!pending) { burst_=0; return false; }
    if (!external_serviced || ++burst_>=2) { burst_=0; return true; }
    return false;
  }
 private:
  unsigned burst_=0;
};
inline Decision inspect(const uint8_t *frame,size_t size,uint8_t unit) {
  Decision d;
  if (!frame || size<8 || size>260 || modbus::word(frame+2)!=0 || modbus::word(frame+4)+6U!=size) { d.malformed=true; return d; }
  d.read.transaction=modbus::word(frame); d.read.unit=frame[6];
  if (frame[7]!=3) { d.exception=1; return d; } // Includes all writes and read/write FC23.
  if (frame[6]!=unit) { d.exception=0x0b; return d; }
  if (size!=12) { d.exception=3; return d; }
  d.read.address=modbus::word(frame+8); d.read.quantity=modbus::word(frame+10);
  if (!modbus::valid(d.read)) d.exception=3;
  return d;
}
inline size_t exception(const uint8_t *request,uint8_t code,uint8_t *out) {
  std::copy_n(request,7,out); modbus::put_word(out+4,3); out[7]=request[7]|0x80; out[8]=code; return 9;
}

// Single-owner socket engine, shared verbatim by host tests and the ESP worker.
// At most two clients and one buffered request/response per client. No data cache.
class Server {
 public:
  explicit Server(Config config):config_(std::move(config)) {
    ::inet_pton(AF_INET,config_.host.c_str(),&upstream_ip_);
    ::inet_pton(AF_INET,config_.client_ip.c_str(),&client_ip_);
  }
  ~Server() { stop(); }
  Server(const Server &)=delete;
  Server &operator=(const Server &)=delete;
  void set_self_ip(uint32_t address) { self_ip_=address; }
  bool safe_upstream() const {
    return upstream_ip_ && client_ip_ &&
        (!self_ip_ || upstream_ip_!=self_ip_) && upstream_ip_!=htonl(0xc0a80401U) &&
        !(upstream_ip_==config_.bind_ip && config_.upstream_port==config_.listen_port);
  }
  void stop() {
    for (auto &c:clients_) close_(c);
    if (listener_>=0) ::close(listener_);
    listener_=-1; upstream_.reset(); stats_.listening=0;
  }
  Stats stats() const {
    auto result=stats_; result.clients=0;
    for (const auto &c:clients_) if (c.fd>=0) ++result.clients;
    result.upstream_connections=upstream_.connections(); return result;
  }
  template<class Gate> modbus::Result read_internal(modbus::Read read,uint64_t deadline,Gate gate) {
    modbus::Result rejected;
    if (!gate() || !safe_upstream() || read.unit!=config_.unit || !modbus::valid(read)) {
      rejected.state=modbus::TransportState::DISABLED; return rejected;
    }
    read.transaction=++transaction_;
    auto result=upstream_.read(config_.host.c_str(),config_.upstream_port,read,deadline);
    if (!gate()) { stop(); rejected.state=modbus::TransportState::IO; return rejected; }
    return result;
  }
  template<class Gate> bool step(Gate gate) {
    if (!gate() || !safe_upstream()) { stop(); return false; }
    if (listener_<0 && !listen_()) return false;
    accept_();
    for (auto &c:clients_) if (c.fd>=0) io_(c);
    for (size_t n=0;n<clients_.size();++n) {
      const auto i=(next_+n)%clients_.size(); auto &c=clients_[i];
      if (c.fd<0 || c.output_size || !c.total || c.used!=c.total) continue;
      next_=(i+1)%clients_.size(); ++stats_.requests;
      const auto decision=inspect(c.input.data(),c.total,config_.unit);
      if (decision.malformed) { ++stats_.errors; close_(c); return true; }
      if (decision.exception) {
        if (decision.exception==1) ++stats_.blocked; else ++stats_.errors;
        c.output_size=exception(c.input.data(),decision.exception,c.output.data()); return true;
      }
      if (!gate()) { stop(); return false; }
      const auto started=modbus::monotonic_ms(); ++stats_.forwarded;
      auto read=decision.read; read.transaction=++transaction_;
      const auto result=upstream_.read(config_.host.c_str(),config_.upstream_port,read,
          std::min(c.deadline,started+UPSTREAM_MS));
      stats_.last_duration_ms=uint32_t(modbus::monotonic_ms()-started);
      if (!gate()) { stop(); return false; }
      if (modbus::monotonic_ms()>=c.deadline) { ++stats_.timeouts; close_(c); return true; }
      if (result.state==modbus::TransportState::OK) {
        std::copy_n(c.input.data(),7,c.output.data());
        modbus::put_word(c.output.data()+4,3+2*read.quantity);
        c.output[7]=3; c.output[8]=uint8_t(2*read.quantity);
        for (unsigned w=0;w<read.quantity;++w) modbus::put_word(c.output.data()+9+2*w,result.words[w]);
        c.output_size=9+2*read.quantity;
      } else {
        ++stats_.errors;
        if (result.state==modbus::TransportState::TIMEOUT) ++stats_.timeouts;
        c.output_size=exception(c.input.data(),result.state==modbus::TransportState::EXCEPTION ? result.exception : 0x0b,c.output.data());
      }
      return true;
    }
    return false;
  }
 private:
  struct Client {
    int fd=-1;
    std::array<uint8_t,260> input{},output{};
    size_t used=0,total=0,output_size=0,sent=0;
    uint64_t deadline=0,frame_deadline=0;
  };
  static bool nonblocking_(int fd) {
    if (fd<0 || fd>=FD_SETSIZE) return false;
    const int flags=::fcntl(fd,F_GETFL,0);
    if (flags<0 || ::fcntl(fd,F_SETFL,flags|O_NONBLOCK)<0) return false;
#ifdef SO_NOSIGPIPE
    const int suppress=1;
    ::setsockopt(fd,SOL_SOCKET,SO_NOSIGPIPE,&suppress,sizeof(suppress));
#endif
    return true;
  }
  static void close_(Client &c) { if (c.fd>=0) ::close(c.fd); c.fd=-1; c.used=c.total=c.output_size=c.sent=0; }
  bool listen_() {
    const auto now=modbus::monotonic_ms();
    if (now<retry_at_) return false;
    listener_=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if (listener_<0) { ++stats_.errors; retry_at_=now+1000; return false; }
    const int reuse=1; ::setsockopt(listener_,SOL_SOCKET,SO_REUSEADDR,&reuse,sizeof(reuse));
    sockaddr_in local{}; local.sin_family=AF_INET; local.sin_port=htons(config_.listen_port); local.sin_addr.s_addr=config_.bind_ip;
    if (!nonblocking_(listener_) || ::bind(listener_,reinterpret_cast<sockaddr *>(&local),sizeof(local))<0 || ::listen(listener_,2)<0) {
      ::close(listener_); listener_=-1; ++stats_.errors; retry_at_=now+1000; return false;
    }
    stats_.listening=1; return true;
  }
  void accept_() {
    for (unsigned n=0;n<4;++n) {
      sockaddr_in remote{}; socklen_t size=sizeof(remote);
      const int fd=::accept(listener_,reinterpret_cast<sockaddr *>(&remote),&size);
      if (fd<0) return;
      Client *slot=nullptr;
      for (auto &c:clients_) if (c.fd<0) { slot=&c; break; }
      if (!slot || remote.sin_addr.s_addr!=client_ip_ || !nonblocking_(fd)) { ::close(fd); ++stats_.rejected; continue; }
      slot->fd=fd; slot->deadline=modbus::monotonic_ms()+IDLE_MS; ++stats_.accepted;
    }
  }
  void io_(Client &c) {
    const auto now=modbus::monotonic_ms();
    if (now>=c.deadline || (c.used && !c.output_size && c.used!=c.total && now>=c.frame_deadline)) { ++stats_.timeouts; close_(c); return; }
    if (c.output_size) {
      int flags=0;
#ifdef MSG_NOSIGNAL
      flags=MSG_NOSIGNAL;
#endif
      const auto n=::send(c.fd,c.output.data()+c.sent,c.output_size-c.sent,flags);
      if (n>0) c.sent+=size_t(n);
      else if (n==0 || (errno!=EAGAIN && errno!=EWOULDBLOCK && errno!=EINTR)) { close_(c); return; }
      if (c.sent==c.output_size) { c.used=c.total=c.output_size=c.sent=0; c.deadline=now+IDLE_MS; }
      return;
    }
    // Read exactly one frame; pipelined following frames remain in the TCP buffer.
    for (unsigned part=0;part<2;++part) {
      const size_t wanted=(c.total ? c.total : 7)-c.used;
      if (!wanted) return;
      const auto n=::recv(c.fd,c.input.data()+c.used,wanted,0);
      if (n==0) { close_(c); return; }
      if (n<0) { if (errno!=EAGAIN && errno!=EWOULDBLOCK && errno!=EINTR) close_(c); return; }
      if (!c.used) { c.deadline=now+REQUEST_MS; c.frame_deadline=now+FRAME_MS; }
      c.used+=size_t(n);
      if (!c.total && c.used==7) {
        const auto length=modbus::word(c.input.data()+4);
        if (modbus::word(c.input.data()+2)!=0 || length<2 || length>254) { ++stats_.errors; close_(c); return; }
        c.total=6+length;
      }
    }
  }
  Config config_;
  Stats stats_;
  modbus::Connection upstream_;
  std::array<Client,2> clients_{};
  int listener_=-1;
  uint32_t self_ip_=0,upstream_ip_=0,client_ip_=0;
  uint16_t transaction_=0;
  size_t next_=0;
  uint64_t retry_at_=0;
};
}  // namespace esphome::alphaess_gateway::proxy
