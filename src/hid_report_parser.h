#pragma once
#include <Arduino.h>
#include <vector>
struct HidReportInfo { uint8_t id; uint16_t page; uint16_t bits; };
class HidReportParser {
 public:
  bool parse(const uint8_t *data, size_t len);
  uint16_t pageFor(uint8_t id) const;
 private:
  std::vector<HidReportInfo> reports;
};

