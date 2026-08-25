#include "ble_remote.h"
#include "hid_report_parser.h"
#include "uac_mic.h"
#include "app_log.h"
#include <BLEClient.h>
#include <BLEAdvertisedDevice.h>
#include <BLE2902.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <map>
#include <host/ble_store.h>

static BleRemote *self=nullptr;
static std::map<uint16_t,uint16_t> pages;
static Preferences blePrefs;
static const BLEUUID HID_SERVICE((uint16_t)0x1812), REPORT_MAP((uint16_t)0x2a4b), REPORT((uint16_t)0x2a4d), REPORT_REF((uint16_t)0x2908);
static const BLEUUID BATTERY_SERVICE((uint16_t)0x180F), BATTERY_LEVEL((uint16_t)0x2A19);
static const BLEUUID ATVV_SERVICE("ab5e0001-5a21-4f05-bc7d-af01f617b664"), ATVV_TX("ab5e0002-5a21-4f05-bc7d-af01f617b664"), ATVV_AUDIO("ab5e0003-5a21-4f05-bc7d-af01f617b664"), ATVV_CTL("ab5e0004-5a21-4f05-bc7d-af01f617b664");

class AdvCallbacks:public BLEAdvertisedDeviceCallbacks{void onResult(BLEAdvertisedDevice d)override{if(self)self->discovered(d);}};
class ConnCallbacks:public BLEClientCallbacks{
 void onConnect(BLEClient*)override{}
 void onDisconnect(BLEClient*)override{if(self)self->disconnected();}
};
class SecurityCallbacks:public BLESecurityCallbacks {
 public:
  uint32_t onPassKeyRequest() override { appLog("蓝牙请求 PIN：使用 Just Works"); return 0; }
  void onPassKeyNotify(uint32_t key) override { appLog(String("蓝牙显示配对码：")+String(key)); }
  bool onSecurityRequest() override { appLog("遥控器请求安全配对：已接受"); return true; }
  bool onConfirmPIN(uint32_t pin) override { appLog(String("确认配对码：")+String(pin)); return true; }
  void onAuthenticationComplete(ble_gap_conn_desc *desc) override {
    appLog((desc&&desc->sec_state.encrypted)?"蓝牙安全配对完成":"蓝牙安全配对未加密");
  }
};
static void notifyThunk(BLERemoteCharacteristic *c,uint8_t*d,size_t n,bool){if(self)self->notified(c,d,n);}
static void atvvAudioThunk(BLERemoteCharacteristic*,uint8_t*d,size_t n,bool){uacMicQueueAdpcm(d,n);}
static void atvvCtlThunk(BLERemoteCharacteristic*,uint8_t*d,size_t n,bool){if(self)self->voiceControl(d,n);}
static void batteryThunk(BLERemoteCharacteristic*,uint8_t*d,size_t n,bool){if(self)self->batteryUpdate(d,n);}
static void scanDone(BLEScanResults){if(self)self->scanFinished();}

void BleRemote::begin(){
 self=this; blePrefs.begin("mi-gateway",false); targetAddress=blePrefs.isKey("remote")?blePrefs.getString("remote",""):"";
 BLEDevice::init("OSZSO Vibe Gateway");
 // Use the NimBLE 3.x security object API. The former static compatibility
 // calls did not reliably apply the bond settings before RC003 service discovery.
 auto security=new BLESecurity();
 security->setCapability(ESP_IO_CAP_NONE);
 security->setAuthenticationMode(ESP_LE_AUTH_REQ_SC_BOND);
 BLEDevice::setSecurityCallbacks(new SecurityCallbacks());
 scanner=BLEDevice::getScan(); scanner->setAdvertisedDeviceCallbacks(new AdvCallbacks(),true); scanner->setActiveScan(true); scanner->setInterval(100);scanner->setWindow(90);
 client=BLEDevice::createClient();client->setClientCallbacks(new ConnCallbacks());
 Serial.printf("BLE initialized; saved remote: %s\n",targetAddress.length()?targetAddress.c_str():"none");
 if(targetAddress.length()){stateText="searching";scanning=true;scanner->start(0,scanDone,false);}
}
void BleRemote::startDiscovery(uint32_t seconds){
 if(client&&client->isConnected())client->disconnect(); if(scanning)scanner->stop();
 results.clear(); stateText="scanning";scanning=true; scanner->start(seconds,scanDone,false);
 Serial.println("BLE scan started from web UI");
}
void BleRemote::setTarget(const String&a){
 targetAddress=a;targetAddress.toLowerCase();blePrefs.putString("remote",targetAddress);
 if(scanning){scanner->stop();scanning=false;}if(client&&client->isConnected())client->disconnect();
 stateText="searching";restartPending=true;
 Serial.printf("BLE target selected: %s\n",targetAddress.c_str());
}
void BleRemote::forget(){
 if(scanning){scanner->stop();scanning=false;}if(client&&client->isConnected())client->disconnect();
 targetAddress="";blePrefs.remove("remote");stateText="idle";
}
void BleRemote::resetPairing(){
 if(scanning){scanner->stop();scanning=false;}if(client&&client->isConnected())client->disconnect();
 // The Arduino 2.x and 3.x BLE stacks can retain incompatible bond records
 // in NVS. This is user-initiated from the web UI; it clears ESP32-side BLE
 // bonds only and leaves the selected remote address intact for re-pairing.
 int rc=ble_store_clear();
 appLog(String("已清除 ESP32 蓝牙配对记录，结果 rc=")+String(rc));
 stateText="searching";reconnectAt=millis()+300;restartPending=true;
}
void BleRemote::discovered(BLEAdvertisedDevice d){
 String a=d.getAddress().toString().c_str();String n=d.haveName()?d.getName().c_str():"未命名设备";
 bool exists=false;for(auto &x:results)if(x.address==a){x.rssi=d.getRSSI();x.name=n;exists=true;break;}
 if(!exists&&results.size()<40)results.push_back({a,n,d.getRSSI(),true});
 if(targetAddress.length()&&a.equalsIgnoreCase(targetAddress)&&!connectPending){
   Serial.printf("BLE target advertisement found: %s, RSSI %d\n",a.c_str(),d.getRSSI());
   if(pending)delete pending;pending=new BLEAdvertisedDevice(d);connectPending=true;scanner->stop();scanning=false;stateText="connecting";
 }
}
String BleRemote::resultsJson(){
 JsonDocument d;JsonArray a=d.to<JsonArray>();for(auto &x:results){JsonObject o=a.add<JsonObject>();o["address"]=x.address;o["name"]=x.name;o["rssi"]=x.rssi;o["connectable"]=x.connectable;}String s;serializeJson(d,s);return s;
}
void BleRemote::disconnected(){atvvTx=nullptr;batterySeen=false;batteryLevel=0;appLog("蓝牙遥控器已断开");stateText=targetAddress.length()?"disconnected":"idle";reconnectAt=millis()+2000;}
void BleRemote::scanFinished(){scanning=false;if(stateText=="scanning")stateText=targetAddress.length()?"disconnected":"idle";}
void BleRemote::notified(BLERemoteCharacteristic*c,uint8_t*d,size_t n){auto it=pages.find(c->getHandle());if(it!=pages.end()&&reportCb)reportCb(it->second,d,n);}
void BleRemote::voiceControl(const uint8_t *data,size_t len){if(!data||!len)return;appLog(String("ATVV 控制：0x")+String(data[0],HEX));if(voiceCtlCb)voiceCtlCb(data,len);}

void BleRemote::batteryUpdate(const uint8_t *data,size_t len){
 if(!data||!len)return;
 uint8_t level=data[0];if(level>100)level=100;
 batteryLevel=level;batterySeen=true;
 appLog(String("蓝牙电量：")+String(level)+"%" );
}

void BleRemote::subscribeBattery(){
 batterySeen=false;batteryLevel=0;
 auto svc=client->getService(BATTERY_SERVICE);
 if(!svc){appLog("蓝牙电量：未发现标准电池服务 0x180F");return;}
 auto chr=svc->getCharacteristic(BATTERY_LEVEL);
 if(!chr){appLog("蓝牙电量：未发现电量特征 0x2A19");return;}
 if(chr->canRead()){
   String value=chr->readValue();
   if(value.length())batteryUpdate(reinterpret_cast<const uint8_t*>(value.c_str()),value.length());
 }
 if(chr->canNotify()){
   bool ok=chr->subscribe(true,batteryThunk);
   appLog(String("蓝牙电量通知：")+(ok?"已订阅":"订阅失败"));
 }
}

bool BleRemote::subscribeHid(){
 auto svc=client->getService(HID_SERVICE);if(!svc){appLog("HID失败：未发现服务 0x1812");return false;}
 pages.clear();auto chars=svc->getCharacteristicsByHandle();
 if(!chars){
   // Arduino-ESP32 3.x can defer the characteristic cache. Ask directly
   // for the RC003 boot-keyboard Report characteristic as a safe fallback.
   auto c=svc->getCharacteristic(REPORT);
   if(c&&c->canNotify()){pages[c->getHandle()]=0x07;bool ok=c->subscribe(true,notifyThunk);appLog(String("HID回退订阅 handle 0x")+String(c->getHandle(),HEX)+(ok?" 成功":" 失败"));return ok;}
   appLog("HID失败：未获取到 Report 特征");return false;
 }
 for(auto &kv:*chars){
   auto c=kv.second;if(!c->getUUID().equals(REPORT)||!c->canNotify())continue;
   // RC003 exposes its boot-keyboard input as the first notifiable Report
   // characteristic. Arduino-ESP32 2.x fails reading its 0x2908 Report
   // Reference descriptor (esp_ble_gattc_get_all_descr: Unknown), so do not
   // fetch descriptors here. The keyboard page covers the physical RC003
   // buttons needed by this first release.
   pages[c->getHandle()]=0x07;
   bool ok=c->subscribe(true,notifyThunk);
   appLog(String("HID订阅 handle 0x")+String(c->getHandle(),HEX)+(ok?" 成功":" 失败"));
   return ok;
 }
 appLog("HID失败：没有可通知的输入报告");return false;
}
void BleRemote::subscribeVoice(){
 auto svc=client->getService(ATVV_SERVICE);if(!svc){Serial.println("ATVV voice service not found");return;}
 atvvTx=svc->getCharacteristic(ATVV_TX);auto ctl=svc->getCharacteristic(ATVV_CTL);auto audio=svc->getCharacteristic(ATVV_AUDIO);
 if(ctl&&ctl->canNotify())ctl->subscribe(true,atvvCtlThunk);else Serial.println("ATVV control characteristic unavailable");
 if(audio&&audio->canNotify())audio->subscribe(true,atvvAudioThunk);else Serial.println("ATVV audio characteristic unavailable");
 if(atvvTx){delay(400);uint8_t caps=0x0A;atvvTx->writeValue(&caps,1,true);Serial.println("ATVV ready; CAPS_VERSION sent");}
}
bool BleRemote::startVoice(){if(!atvvTx||!client||!client->isConnected())return false;uint8_t cmd=0x0C;atvvTx->writeValue(&cmd,1,true);Serial.println("ATVV microphone opened");return true;}
void BleRemote::stopVoice(){if(!atvvTx||!client||!client->isConnected())return;uint8_t cmd=0x0D;atvvTx->writeValue(&cmd,1,true);Serial.println("ATVV microphone closed");}
void BleRemote::connectTarget(){
 connectPending=false;if(!pending)return;BLEAdvertisedDevice*d=pending;pending=nullptr;
 Serial.printf("BLE connecting: %s\n",d->getAddress().toString().c_str());stateText="connecting";bool ok=client->connect(d);delete d;if(!ok){Serial.println("BLE connection failed");stateText="failed";reconnectAt=millis()+3000;return;}
 appLog("蓝牙已连接，正在进行安全绑定");stateText="pairing";
 if(!client->secureConnection()){
   appLog("蓝牙安全绑定失败；暂不读取 HID 服务");stateText="auth_error";client->disconnect();return;
 }
 appLog("蓝牙安全绑定完成，正在初始化 HID");
 if(subscribeHid()){subscribeVoice();subscribeBattery();stateText="connected";appLog("遥控器已连接，HID 就绪");}else{stateText="hid_error";client->disconnect();}
}
void BleRemote::loop(){
 if(connectPending)connectTarget();
 if(restartPending){restartPending=false;scanning=true;scanner->start(0,scanDone,false);}
 if(targetAddress.length()&&!client->isConnected()&&!scanning&&millis()>=reconnectAt&&stateText!="scanning"){
   stateText="searching";scanning=true;scanner->start(0,scanDone,false);
 }
}
