#pragma once
#include "modbus_read.h"
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

namespace esphome::alphaess_gateway::modbus {
enum class TransportState { OK, DISABLED, INVALID_REQUEST, CONNECT, TIMEOUT, IO, FRAME, EXCEPTION };
struct Result {
  TransportState state = TransportState::IO;
  std::array<uint16_t, 125> words{};
  uint8_t exception = 0;
};
inline uint64_t monotonic_ms() {
  timespec now{};
  clock_gettime(CLOCK_MONOTONIC, &now);
  return uint64_t(now.tv_sec) * 1000U + uint64_t(now.tv_nsec) / 1000000U;
}
class Socket {
 public:
  explicit Socket(int fd) : fd_(fd) {}
  ~Socket() { if (fd_ >= 0) ::close(fd_); }
  Socket(const Socket &) = delete;
  Socket &operator=(const Socket &) = delete;
 private:
  int fd_;
};
inline bool ready(int fd, bool writing, uint64_t deadline) {
  if (fd < 0 || fd >= FD_SETSIZE) return false;
  for (;;) {
    const uint64_t now = monotonic_ms();
    if (now >= deadline) return false;
    const uint64_t remaining = deadline - now;
    if (remaining > 60000) return false;
    timeval wait{};
    wait.tv_sec = static_cast<decltype(wait.tv_sec)>(remaining / 1000);
    wait.tv_usec = static_cast<decltype(wait.tv_usec)>((remaining % 1000) * 1000);
    fd_set set;
    FD_ZERO(&set);
    FD_SET(fd, &set);
    const int n = ::select(fd + 1, writing ? nullptr : &set,
                           writing ? &set : nullptr, nullptr, &wait);
    if (n > 0) return true;
    if (n == 0 || errno != EINTR) return false;
  }
}

// A connection has exactly one owner and one in-flight FC03 transaction. On any
// transport/framing failure it is discarded; no retry extends the caller's deadline.
class Connection {
 public:
  ~Connection() { reset(); }
  Connection()=default;
  Connection(const Connection &)=delete;
  Connection &operator=(const Connection &)=delete;
  void reset() { if (fd_>=0) ::close(fd_); fd_=-1; }
  uint32_t connections() const { return connections_; }
  Result read(const char *host,uint16_t port,const Read &read,uint64_t deadline) {
    Result result;
    auto failed=[&](TransportState state) { reset(); result.state=state; return result; };
    std::array<uint8_t,12> bytes{};
    if (!request(read,bytes) || !host || !port) return failed(TransportState::INVALID_REQUEST);
    sockaddr_in target{}; target.sin_family=AF_INET; target.sin_port=htons(port);
    if (::inet_pton(AF_INET,host,&target.sin_addr)!=1 || target.sin_addr.s_addr==INADDR_ANY)
      return failed(TransportState::DISABLED);
    if (fd_>=0 && (address_!=target.sin_addr.s_addr || port_!=port)) reset();
    if (fd_>=0) {
      uint8_t extra;
      const auto n=::recv(fd_,&extra,1,MSG_PEEK|MSG_DONTWAIT);
      if (n==0) reset();
      else if (n>0) return failed(TransportState::FRAME);
      else if (errno!=EAGAIN && errno!=EWOULDBLOCK) reset();
    }
    if (fd_<0) {
      fd_=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
      if (fd_<0 || fd_>=FD_SETSIZE) return failed(TransportState::CONNECT);
      const int flags=::fcntl(fd_,F_GETFL,0);
      if (flags<0 || ::fcntl(fd_,F_SETFL,flags|O_NONBLOCK)<0) return failed(TransportState::IO);
#ifdef SO_NOSIGPIPE
      const int suppress=1;
      ::setsockopt(fd_,SOL_SOCKET,SO_NOSIGPIPE,&suppress,sizeof(suppress));
#endif
      if (::connect(fd_,reinterpret_cast<sockaddr *>(&target),sizeof(target))<0) {
        if (errno!=EINPROGRESS && errno!=EWOULDBLOCK) return failed(TransportState::CONNECT);
        if (!ready(fd_,true,deadline)) return failed(TransportState::TIMEOUT);
        int error=0; socklen_t size=sizeof(error);
        if (::getsockopt(fd_,SOL_SOCKET,SO_ERROR,&error,&size)<0 || error) return failed(TransportState::CONNECT);
      }
      address_=target.sin_addr.s_addr; port_=port; ++connections_;
    }
    size_t sent=0;
    while (sent<bytes.size()) {
      if (!ready(fd_,true,deadline)) return failed(TransportState::TIMEOUT);
      int flags=0;
#ifdef MSG_NOSIGNAL
      flags=MSG_NOSIGNAL;
#endif
      const auto n=::send(fd_,bytes.data()+sent,bytes.size()-sent,flags);
      if (n>0) sent+=size_t(n);
      else if (n<0 && (errno==EAGAIN || errno==EWOULDBLOCK || errno==EINTR)) continue;
      else return failed(TransportState::IO);
    }
    Decoder decoder(read); std::array<uint8_t,260> incoming{};
    for (;;) {
      if (!ready(fd_,false,deadline)) return failed(TransportState::TIMEOUT);
      const auto n=::recv(fd_,incoming.data(),incoming.size(),0);
      if (n<0 && (errno==EAGAIN || errno==EWOULDBLOCK || errno==EINTR)) continue;
      if (n<=0) return failed(TransportState::IO);
      switch (decoder.push(incoming.data(),size_t(n))) {
        case FrameState::WAITING: break;
        case FrameState::COMPLETE: result.state=TransportState::OK; result.words=decoder.words(); return result;
        case FrameState::EXCEPTION: result.state=TransportState::EXCEPTION; result.exception=decoder.exception(); return result;
        case FrameState::INVALID: return failed(TransportState::FRAME);
      }
    }
  }
 private:
  int fd_=-1;
  uint32_t address_=0,connections_=0;
  uint16_t port_=0;
};

inline Result read_holding(const char *host,uint16_t port,const Read &read,uint64_t deadline) {
  Connection connection;
  return connection.read(host,port,read,deadline);
}
}  // namespace esphome::alphaess_gateway::modbus
