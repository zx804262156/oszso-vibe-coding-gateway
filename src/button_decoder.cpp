// RC003 mappings derived from daishuge/mi-remote-gateway (GPL-3.0-or-later),
// which in turn credits shammysha/esphome-ble-mi-remote (Apache-2.0).
#include "button_decoder.h"

static Button decodeKeyboard(const uint8_t *d, size_t n) {
  if (n < 3) return Button::UNKNOWN;
  uint8_t key = 0;
  for (size_t i = 2; i < n && i < 8; ++i) if (d[i]) { key = d[i]; break; }
  switch (key) {
    case 0x00: return Button::NONE; case 0x52: return Button::UP;
    case 0x51: return Button::DOWN; case 0x50: return Button::LEFT;
    case 0x4f: return Button::RIGHT; case 0x28: return Button::OK;
    case 0x4a: return Button::HOME; case 0x66: return Button::POWER;
    case 0x65: return Button::MENU; case 0x80: return Button::VOL_UP;
    case 0x81: return Button::VOL_DOWN; case 0x3e: return Button::VOICE;
    case 0xf1: case 0x29: return Button::BACK; case 0x35: return Button::TV;
    default: return Button::UNKNOWN;
  }
}

static const Button bitMap[24] = {
  Button::OK, Button::UP, Button::DOWN, Button::LEFT, Button::RIGHT,
  Button::POWER, Button::VOICE, Button::VOL_UP, Button::VOL_DOWN,
  Button::UNKNOWN, Button::UNKNOWN, Button::UNKNOWN, Button::UNKNOWN,
  Button::UNKNOWN, Button::UNKNOWN, Button::UNKNOWN, Button::UNKNOWN,
  Button::MENU, Button::HOME, Button::BACK, Button::UNKNOWN, Button::UNKNOWN,
  Button::UNKNOWN, Button::UNKNOWN
};

static Button decodeConsumer(const uint8_t *d, size_t n) {
  if (n < 2) return Button::UNKNOWN;
  if (n == 3) {
    uint32_t bits = d[0] | ((uint32_t)d[1] << 8) | ((uint32_t)d[2] << 16);
    if (!bits) return Button::NONE;
    for (uint8_t i = 0; i < 24; ++i) if (bits & (1UL << i)) return bitMap[i];
  }
  uint16_t u = d[0] | ((uint16_t)d[1] << 8);
  switch (u) {
    case 0: return Button::NONE; case 0x41: case 0xcd: return Button::OK;
    case 0x42: return Button::UP; case 0x43: return Button::DOWN;
    case 0x44: return Button::LEFT; case 0x45: return Button::RIGHT;
    case 0x30: return Button::POWER; case 0xcf: return Button::VOICE;
    case 0xe9: return Button::VOL_UP; case 0xea: return Button::VOL_DOWN;
    case 0x40: return Button::MENU; case 0x223: return Button::HOME;
    case 0x224: return Button::BACK; default: return Button::UNKNOWN;
  }
  return Button::UNKNOWN;
}

Button decodeRemoteReport(uint16_t usagePage, const uint8_t *data, size_t len) {
  if (!data || !len) return Button::NONE;
  if (usagePage == 0x07) return decodeKeyboard(data, len);
  if (usagePage == 0x0c) return decodeConsumer(data, len);
  return Button::UNKNOWN;
}

