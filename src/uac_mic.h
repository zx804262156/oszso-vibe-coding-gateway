#pragma once
#include <stddef.h>
#include <stdint.h>
void uacMicInit();
void uacMicBegin();
void uacMicReset();
void uacMicSync(int16_t predictor,int8_t stepIndex);
void uacMicFeedAdpcm(const uint8_t *data,size_t length);
void uacMicQueueAdpcm(const uint8_t *data,size_t length);
void uacMicLoop();
uint32_t uacMicPackets();
uint32_t uacMicDroppedPackets();
uint32_t uacMicUsbShortWrites();
uint8_t uacMicQueueDepth();
