#pragma once
#include <Arduino.h>

class WifiManager {
 public:
  void begin();
  void loop();
  String statusJson() const;
  String networksJson() const;
  void scan();
  bool configure(const String &ssid, const String &password, String &error);
  void forget();
 private:
  String savedSsid, savedPassword;
  int lastScan=-2;
  bool connecting=false;
  uint32_t connectStarted=0;
  bool wasConnected=false;
  uint32_t lastAttempt=0;
  void connectSaved();
};

