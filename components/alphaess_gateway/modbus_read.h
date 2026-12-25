#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace esphome::alphaess_gateway::modbus {

struct Read {
  uint16_t transaction;
  uint8_t unit;
  uint16_t address;
  uint16_t quantity;
};

inline uint16_t word(const uint8_t *p) {
  return uint16_t((uint16_t(p[0]) << 8) | p[1]);
}
inline void put_word(uint8_t *p, uint16_t n) {
  p[0] = uint8_t(n >> 8);
  p[1] = uint8_t(n);
}
inline bool valid(const Read &r) {
  return r.unit > 0 && r.unit <= 247 && r.quantity > 0 && r.quantity <= 125 &&
         uint32_t(r.address) + r.quantity <= 65536U;
}

// No function-code parameter: this API can only construct FC03 read requests.
inline bool request(const Read &r, std::array<uint8_t, 12> &out) {
  out.fill(0);
  if (!valid(r)) return false;
  put_word(out.data(), r.transaction);
  put_word(out.data() + 4, 6);
  out[6] = r.unit;
  out[7] = 3;
  put_word(out.data() + 8, r.address);
  put_word(out.data() + 10, r.quantity);
  return true;
}

enum class FrameState { WAITING, COMPLETE, EXCEPTION, INVALID };

class Decoder {
 public:
  explicit Decoder(Read expected) : expected_(expected) {
    if (!valid(expected)) state_ = FrameState::INVALID;
  }

  FrameState push(const uint8_t *p, size_t n) {
    if (n == 0) return state_;
    if (state_ != FrameState::WAITING || p == nullptr || n > bytes_.size() - used_)
      return state_ = FrameState::INVALID;
    std::memcpy(bytes_.data() + used_, p, n);
    used_ += n;
    if (used_ < 7) return state_;
    const auto *b = bytes_.data();
    const uint16_t length = word(b + 4);
    if (word(b) != expected_.transaction || word(b + 2) != 0 ||
        b[6] != expected_.unit || length < 3 || length > 254)
      return state_ = FrameState::INVALID;
    const size_t total = 6U + length;
    if (used_ > total) return state_ = FrameState::INVALID;
    if (used_ >= 8) {
      if (b[7] == 0x83) {
        if (length != 3) return state_ = FrameState::INVALID;
      } else if (b[7] != 3 || length != 3U + 2U * expected_.quantity) {
        return state_ = FrameState::INVALID;
      }
    }
    if (used_ < total) return state_;
    if (b[7] == 0x83) {
      exception_ = b[8];
      return state_ = exception_ == 0 ? FrameState::INVALID : FrameState::EXCEPTION;
    }
    if (b[8] != expected_.quantity * 2U) return state_ = FrameState::INVALID;
    for (size_t i = 0; i < expected_.quantity; ++i)
      words_[i] = word(b + 9 + i * 2);
    return state_ = FrameState::COMPLETE;
  }

  const std::array<uint16_t, 125> &words() const { return words_; }
  uint8_t exception() const { return exception_; }

 private:
  Read expected_;
  std::array<uint8_t, 260> bytes_{};
  std::array<uint16_t, 125> words_{};
  size_t used_ = 0;
  uint8_t exception_ = 0;
  FrameState state_ = FrameState::WAITING;
};
}  // namespace esphome::alphaess_gateway::modbus
