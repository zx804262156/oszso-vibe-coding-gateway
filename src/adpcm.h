#pragma once
#include <stddef.h>
#include <stdint.h>

struct AdpcmState { int16_t predictor; int8_t stepIndex; };
void adpcmReset(AdpcmState &state);
void adpcmSync(AdpcmState &state,int16_t predictor,int8_t stepIndex);
size_t adpcmDecode(const uint8_t *input, size_t inputLen, int16_t *output, AdpcmState &state);
