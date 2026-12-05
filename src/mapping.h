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
  String profilesJson() const;
  bool selectProfile(const String &id, String &error);
  bool createProfile(const String &name, String &id, String &error);
  bool deleteProfile(const String &id, String &error);
 private:
  ButtonMapping map[(uint8_t)Button::UNKNOWN];
  struct Profile { String id; String name; };
  static const uint8_t MAX_PROFILES = 4;
  Profile profiles[MAX_PROFILES];
  uint8_t profileCount=0;
  String activeProfile;
  void defaults();
  void persist();
  void persistProfiles();
  void loadProfile(const String &id);
  int profileIndex(const String &id) const;
};

