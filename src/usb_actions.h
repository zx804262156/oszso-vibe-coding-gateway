#pragma once
#include <Arduino.h>
void usbActionsBegin();
void runUsbAction(const String &action);
void pressUsbAction(const String &action);
void releaseUsbAction();
bool usbDeviceStarted();
bool usbDeviceMounted();
