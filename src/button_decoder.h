#pragma once
#include "types.h"

Button decodeRemoteReport(uint16_t usagePage, const uint8_t *data, size_t len);

