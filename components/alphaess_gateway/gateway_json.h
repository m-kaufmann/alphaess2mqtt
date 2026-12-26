#pragma once
#include "esphome/components/json/json_util.h"

namespace esphome::alphaess_gateway::web {
// Gateway documents are larger than individual ESPHome entity payloads.
inline std::string build_json(const json::json_build_t &build) {
  JsonDocument document(json::heap_json_allocator());
  build(document.to<JsonObject>());
  if (document.overflowed()) return "";
  const size_t length = measureJson(document);
  if (length > 16384) return "";
  std::string result;
  result.reserve(length);
  if (serializeJson(document, result) != length) return "";
  return result;
}
}
