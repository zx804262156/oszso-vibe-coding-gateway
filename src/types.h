#pragma once
#include <Arduino.h>

enum class Button : uint8_t {
  NONE, UP, DOWN, LEFT, RIGHT, OK, BACK, HOME, MENU,
  VOL_UP, VOL_DOWN, POWER, VOICE, TV, UNKNOWN
};

inline const char *buttonName(Button b) {
  switch (b) {
    case Button::NONE: return "NONE"; case Button::UP: return "UP";
    case Button::DOWN: return "DOWN"; case Button::LEFT: return "LEFT";
    case Button::RIGHT: return "RIGHT"; case Button::OK: return "OK";
    case Button::BACK: return "BACK"; case Button::HOME: return "HOME";
    case Button::MENU: return "MENU"; case Button::VOL_UP: return "VOL_UP";
    case Button::VOL_DOWN: return "VOL_DOWN"; case Button::POWER: return "POWER";
    case Button::VOICE: return "VOICE"; case Button::TV: return "TV";
    default: return "UNKNOWN";
  }
}

inline Button buttonFromName(const String &s) {
  for (uint8_t i = 0; i < (uint8_t)Button::UNKNOWN; ++i) {
    Button b = (Button)i;
    if (s == buttonName(b)) return b;
  }
  return Button::UNKNOWN;
}

