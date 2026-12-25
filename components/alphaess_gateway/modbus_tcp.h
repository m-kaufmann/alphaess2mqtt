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

// Numeric IPv4 in this first milestone. One absolute deadline covers connect,
// all partial sends and all fragments; no hidden retry extends the budget.
inline Result read_holding(const char *host, uint16_t port, const Read &read,
                           uint64_t deadline) {
  Result result;
  std::array<uint8_t, 12> bytes{};
  if (!request(read, bytes) || host == nullptr || port == 0) {
    result.state = TransportState::INVALID_REQUEST;
    return result;
  }
  sockaddr_in target{};
  target.sin_family = AF_INET;
  target.sin_port = htons(port);
  if (::inet_pton(AF_INET, host, &target.sin_addr) != 1 ||
      target.sin_addr.s_addr == INADDR_ANY) {
    result.state = TransportState::DISABLED;
    return result;
  }
  const int fd = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  Socket cleanup(fd);
  if (fd < 0 || fd >= FD_SETSIZE) { result.state = TransportState::CONNECT; return result; }
  const int flags = ::fcntl(fd, F_GETFL, 0);
  if (flags < 0 || ::fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) return result;
#ifdef SO_NOSIGPIPE
  const int suppress = 1;
  ::setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &suppress, sizeof(suppress));
#endif
  if (::connect(fd, reinterpret_cast<sockaddr *>(&target), sizeof(target)) < 0) {
    if (errno != EINPROGRESS && errno != EWOULDBLOCK) {
      result.state = TransportState::CONNECT;
      return result;
    }
    if (!ready(fd, true, deadline)) { result.state = TransportState::TIMEOUT; return result; }
    int error = 0;
    socklen_t size = sizeof(error);
    if (::getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &size) < 0 || error != 0) {
      result.state = TransportState::CONNECT;
      return result;
    }
  }
  size_t sent = 0;
  while (sent < bytes.size()) {
    if (!ready(fd, true, deadline)) { result.state = TransportState::TIMEOUT; return result; }
    int send_flags = 0;
#ifdef MSG_NOSIGNAL
    send_flags = MSG_NOSIGNAL;
#endif
    const auto n = ::send(fd, bytes.data() + sent, bytes.size() - sent, send_flags);
    if (n > 0) sent += size_t(n);
    else if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)) continue;
    else return result;
  }
  Decoder decoder(read);
  std::array<uint8_t, 260> incoming{};
  for (;;) {
    if (!ready(fd, false, deadline)) { result.state = TransportState::TIMEOUT; return result; }
    const auto n = ::recv(fd, incoming.data(), incoming.size(), 0);
    if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)) continue;
    if (n <= 0) return result;
    switch (decoder.push(incoming.data(), size_t(n))) {
      case FrameState::WAITING: break;
      case FrameState::COMPLETE:
        result.state = TransportState::OK;
        result.words = decoder.words();
        return result;
      case FrameState::EXCEPTION:
        result.state = TransportState::EXCEPTION;
        result.exception = decoder.exception();
        return result;
      case FrameState::INVALID:
        result.state = TransportState::FRAME;
        return result;
    }
  }
}
}  // namespace esphome::alphaess_gateway::modbus
