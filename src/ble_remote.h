#pragma once
#include <Arduino.h>
#include <BLEDevice.h>
#include <vector>
#include <functional>

struct ScanItem { String address; String name; int rssi; bool connectable; };

class BleRemote {
 public:
  using ButtonCallback=std::function<void(uint16_t,const uint8_t*,size_t)>;
  using VoiceControlCallback=std::function<void(const uint8_t*,size_t)>;
  void begin();
  void loop();
  void startDiscovery(uint32_t seconds=8);
  void setTarget(const String &address);
  void forget();
  void resetPairing();
  String target() const{return targetAddress;}
  String state() const{return stateText;}
  String resultsJson();
  uint8_t battery() const{return batteryLevel;}
  bool batteryKnown() const{return batterySeen;}
  bool voiceReady() const{return atvvTx!=nullptr;}
  bool startVoice();
  void stopVoice();
  void onReport(ButtonCallback cb){reportCb=cb;}
  void onVoiceControl(VoiceControlCallback cb){voiceCtlCb=cb;}
  void discovered(BLEAdvertisedDevice d);
  void disconnected();
  void scanFinished();
  void notified(BLERemoteCharacteristic *chr,uint8_t *data,size_t len);
  void voiceControl(const uint8_t *data,size_t len);
  void batteryUpdate(const uint8_t *data,size_t len);
 private:
  String targetAddress,stateText="idle";
  std::vector<ScanItem> results;
  BLEAdvertisedDevice *pending=nullptr;
  BLEClient *client=nullptr;
  BLEScan *scanner=nullptr;
  BLERemoteCharacteristic *atvvTx=nullptr;
  ButtonCallback reportCb;
  VoiceControlCallback voiceCtlCb;
  uint8_t batteryLevel=0;
  bool batterySeen=false;
  bool connectPending=false,restartPending=false;
  bool scanning=false;
  uint32_t reconnectAt=0;
  void connectTarget();
  bool subscribeHid();
  void subscribeVoice();
  void subscribeBattery();
};
