#pragma once
#include "types.h"
#include <ArduinoJson.h>

struct ButtonMapping { String shortAction; String longAction; bool repeat; };

class MappingStore {
 public:
  void begin();
  ButtonMapping get(Button b) const;
  String json() const;
  bool loadJson(const String &json, String &error);
  void reset();
 private:
  ButtonMapping map[(uint8_t)Button::UNKNOWN];
  void defaults();
  void persist();
};

