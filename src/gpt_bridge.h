#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include "gpt_pattern.h"

struct GptLight {const char *state;uint32_t color;uint8_t brightness;GptPattern pattern{};uint32_t elapsedMs=0;};
void gptBridgeBegin(WebServer &server);
GptLight gptBridgeLight();
