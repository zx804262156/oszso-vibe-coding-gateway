#pragma once
#include <Arduino.h>

void buttonLedBegin();
// BLE callbacks only queue an event; GPIO/RMT writes run in the main loop.
void buttonLedPulse();
void buttonLedLoop(bool voiceActive);
String buttonLedJson();
bool buttonLedConfigure(const String &json, String &error);
bool buttonLedTest(const String &target="both");
