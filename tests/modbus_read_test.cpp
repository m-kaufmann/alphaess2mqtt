#include "modbus_read.h"
#include "firmware_policy.h"
#include <cassert>
#include <iostream>
#include <vector>
using namespace esphome::alphaess_gateway::modbus;

static std::vector<uint8_t> answer(const Read &r) {
  std::vector<uint8_t> b(9 + 2 * r.quantity);
  put_word(b.data(), r.transaction);
  put_word(b.data() + 4, uint16_t(3 + 2 * r.quantity));
  b[6] = r.unit; b[7] = 3; b[8] = uint8_t(2 * r.quantity);
  for (unsigned n = 0; n < r.quantity; ++n) put_word(b.data() + 9 + 2 * n, uint16_t(65535 - n));
  return b;
}
int main() {
  const Read read{0xffff, 85, 0x22, 3};
  std::array<uint8_t, 12> request_bytes{};
  assert(request(read, request_bytes));
  const std::array<uint8_t, 12> expected{255,255,0,0,0,6,85,3,0,34,0,3};
  assert(request_bytes == expected);
  for (auto bad : {Read{1,0,0,1}, Read{1,248,0,1}, Read{1,1,0,0},
                   Read{1,1,0,126}, Read{1,1,65535,2}}) {
    assert(!request(bad, request_bytes));
    for (auto value : request_bytes) assert(value == 0);
  }
  for (unsigned unit = 1; unit <= 247; ++unit) {
    assert(request({1,uint8_t(unit),0,125}, request_bytes));
    assert(request_bytes[7] == 3);  // all accepted requests remain read-only
  }
  const auto b = answer(read);
  for (size_t split = 0; split <= b.size(); ++split) {
    Decoder decoder(read);
    auto state = decoder.push(b.data(), split);
    if (split < b.size()) assert(state == FrameState::WAITING);
    assert(decoder.push(b.data() + split, b.size() - split) == FrameState::COMPLETE);
    assert(decoder.words()[0] == 65535 && decoder.words()[2] == 65533);
  }
  Decoder single(read);
  for (size_t n = 0; n < b.size(); ++n)
    assert(single.push(&b[n], 1) == (n + 1 == b.size() ? FrameState::COMPLETE : FrameState::WAITING));
  for (size_t index : {size_t(0), size_t(2), size_t(5), size_t(6), size_t(7), size_t(8)}) {
    auto bad = b; bad[index] ^= 1;
    Decoder decoder(read);
    assert(decoder.push(bad.data(), bad.size()) == FrameState::INVALID);
  }
  auto trailing = b; trailing.push_back(0);
  Decoder extra(read);
  assert(extra.push(trailing.data(), trailing.size()) == FrameState::INVALID);
  assert(single.push(b.data(), 1) == FrameState::INVALID);
  const std::array<uint8_t, 9> exception{255,255,0,0,0,3,85,0x83,2};
  Decoder except(read);
  assert(except.push(exception.data(), exception.size()) == FrameState::EXCEPTION);
  assert(except.exception() == 2);
  const Read maximum{1,247,65411,125};
  const auto big = answer(maximum);
  Decoder bound(maximum);
  assert(bound.push(big.data(), big.size()) == FrameState::COMPLETE);
  assert(bound.words()[124] == 65411);
  std::array<uint8_t, 261> overflow{};
  Decoder capped(read);
  assert(capped.push(overflow.data(), overflow.size()) == FrameState::INVALID);

  namespace fw = esphome::alphaess_gateway::firmware;
  fw::Candidate c;
  c.current="0.1.0-dev"; c.latest="0.1.0";
  c.url="https://m-kaufmann.github.io/alphaess2mqtt/firmware/esp32-4mb-v1/0.1.0/firmware.ota.bin";
  c.md5=std::string(32,'a'); c.available=true; c.verified=true; c.checked_at=100;
  assert(fw::reject(c,100).empty());
  c.url="https://m-kaufmann.github.io/fritz2mqtt/firmware/esp32-4mb-v1/0.1.0/firmware.ota.bin";
  assert(!fw::reject(c,100).empty());
  c.url="http://m-kaufmann.github.io/alphaess2mqtt/firmware/esp32-4mb-v1/0.1.0/firmware.ota.bin";
  assert(!fw::reject(c,100).empty());
  c.url="https://m-kaufmann.github.io/alphaess2mqtt/firmware/esp32-8mb-v1/0.1.0/firmware.ota.bin";
  assert(!fw::reject(c,100).empty());
  std::cout << "FC03 framing, fragmentation, bounds, exceptions and OTA project/profile policy passed\n";
}
