#pragma once
#include <Arduino.h>
void usbActionsBegin();
void runUsbAction(const String &action);
bool pressUsbAction(const String &action);
void releaseUsbAction();
bool usbDeviceStarted();
bool usbDeviceMounted();
