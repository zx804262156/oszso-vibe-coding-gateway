#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include "ble_remote.h"
#include "button_decoder.h"
#include "mapping.h"
#include "usb_actions.h"
#include "wifi_manager.h"
#include "web_ui.h"
#include "web_ui_extra.h"
#include "web_theme_dark.h"
#include "web_console.h"
#include "remote_user_asset.h"
#include "uac_mic.h"
#include "app_log.h"
#include "button_led.h"
#include "gpt_bridge.h"

static WebServer server(80);
static BleRemote remote;
static MappingStore mappings;
static WifiManager wifi;
static volatile Button activeButton=Button::NONE;
static volatile uint32_t pressAt=0,lastRepeat=0;
static volatile bool longFired=false;
static volatile Button releasedPending=Button::NONE;
static volatile Button lastEvent=Button::NONE;
static volatile bool voiceActive=false;
static volatile int8_t voiceRequest=0;
static volatile bool voiceKeyDown=false;
static volatile int8_t voiceStreamRequest=0;
static bool voiceShortcutHeld=false;
static uint32_t bootLowSince=0;
static bool bootResetDone=false;

static void holdVoiceShortcut(){
 if(voiceShortcutHeld)return;
 if(!usbDeviceMounted()){appLog("语音快捷键未发送：USB OTG 主机未连接");return;}
 const String action=mappings.get(Button::VOICE).shortAction;
 voiceShortcutHeld=pressUsbAction(action);
 if(voiceShortcutHeld)appLog(String("语音键按住：保持快捷键 ")+action);
}
static void endVoiceSession(const char *reason){
 if(voiceShortcutHeld){releaseUsbAction();voiceShortcutHeld=false;appLog(String("语音快捷键已释放：")+reason);}
 voiceActive=false;voiceKeyDown=false;voiceRequest=0;
}

static void jsonReply(const String&s){server.send(200,"application/json; charset=utf-8",s);}
static void setupWeb(){
 gptBridgeBegin(server);
 server.on("/",HTTP_GET,[]{server.setContentLength(CONTENT_LENGTH_UNKNOWN);server.send_P(200,"text/html; charset=utf-8",INDEX_HTML);server.sendContent_P(WEB_UI_EXTRA_PREFIX);for(size_t off=0;off<REMOTE_USER_PNG_B64_LEN;off+=16384){size_t n=REMOTE_USER_PNG_B64_LEN-off;if(n>16384)n=16384;server.sendContent_P(REMOTE_USER_PNG_B64+off,n);}server.sendContent_P(WEB_UI_EXTRA_SUFFIX);server.sendContent_P(WEB_UI_DARK_OVERRIDE);server.sendContent_P(WEB_CONSOLE);server.sendContent("</body></html>");});
 server.on("/api/status",HTTP_GET,[]{JsonDocument d;d["ble"]=remote.state();d["target"]=remote.target();d["battery"]=remote.battery();d["batteryKnown"]=remote.batteryKnown();d["voiceReady"]=remote.voiceReady();d["voiceActive"]=voiceActive;d["voiceShortcutHeld"]=voiceShortcutHeld;d["usbStarted"]=usbDeviceStarted();d["usbMounted"]=usbDeviceMounted();d["uacReady"]=uacMicReady();d["audioPackets"]=uacMicPackets();d["audioDropped"]=uacMicDroppedPackets();d["audioUsbShortWrites"]=uacMicUsbShortWrites();d["audioQueueDepth"]=uacMicQueueDepth();d["audioSampleRate"]=uacMicSampleRate();d["audioBits"]=uacMicBitsPerSample();d["audioChannels"]=uacMicChannels();Button e=lastEvent;d["lastButton"]=e==Button::NONE?"":buttonName(e);lastEvent=Button::NONE;String s;serializeJson(d,s);jsonReply(s);});
 server.on("/api/capabilities",HTTP_GET,[]{JsonDocument d;JsonArray adapters=d["remoteAdapters"].to<JsonArray>();adapters.add("xiaomi-rc003");d["genericBleHid"]=false;d["voiceAdapters"]=1;d["usbHid"]=true;d["usbUac1"]=true;d["audioSampleRate"]=uacMicSampleRate();d["audioBits"]=uacMicBitsPerSample();d["audioChannels"]=uacMicChannels();d["profiles"]=true;d["maxProfiles"]=4;d["firmwareVersion"]="0.4";String s;serializeJson(d,s);jsonReply(s);});
 server.on("/api/audio",HTTP_GET,[]{JsonDocument d;d["ready"]=uacMicReady();d["usbMounted"]=usbDeviceMounted();d["voiceReady"]=remote.voiceReady();d["voiceActive"]=voiceActive;d["sampleRate"]=uacMicSampleRate();d["bits"]=uacMicBitsPerSample();d["channels"]=uacMicChannels();d["packets"]=uacMicPackets();d["dropped"]=uacMicDroppedPackets();d["usbShortWrites"]=uacMicUsbShortWrites();d["queueDepth"]=uacMicQueueDepth();String s;serializeJson(d,s);jsonReply(s);});
 server.on("/api/logs",HTTP_GET,[]{jsonReply(appLogJson());});
 server.on("/api/led",HTTP_GET,[]{jsonReply(buttonLedJson());});
 server.on("/api/led",HTTP_POST,[]{String error;if(!buttonLedConfigure(server.arg("plain"),error)){server.send(400,"text/plain; charset=utf-8",error);return;}jsonReply(buttonLedJson());});
 server.on("/api/led/test",HTTP_POST,[]{String target="both";if(server.arg("plain").length()){JsonDocument d;if(deserializeJson(d,server.arg("plain"))){server.send(400,"text/plain; charset=utf-8","测试配置格式错误");return;}target=d["target"]|"both";}if(target!="both"&&target!="voice"&&target!="key"){server.send(400,"text/plain; charset=utf-8","未知灯光测试类型");return;}if(!buttonLedTest(target)){server.send(409,"text/plain; charset=utf-8","请先启用指示灯，并在语音结束后测试");return;}jsonReply("{\"ok\":true}");});
 server.on("/api/wifi",HTTP_GET,[]{jsonReply(wifi.statusJson());});
 server.on("/api/wifi/scan",HTTP_POST,[]{wifi.scan();jsonReply("{\"ok\":true}");});
 server.on("/api/wifi/networks",HTTP_GET,[]{jsonReply(wifi.networksJson());});
 server.on("/api/wifi",HTTP_POST,[]{JsonDocument d;String e;if(deserializeJson(d,server.arg("plain"))){server.send(400,"text/plain","配置格式错误");return;}if(!wifi.configure(d["ssid"]|"",d["password"]|"",e)){server.send(400,"text/plain",e);return;}jsonReply("{\"ok\":true}");});
 server.on("/api/wifi/forget",HTTP_POST,[]{wifi.forget();jsonReply("{\"ok\":true}");});
 server.on("/api/scan",HTTP_POST,[]{remote.startDiscovery();jsonReply("{\"ok\":true}");});
 server.on("/api/devices",HTTP_GET,[]{jsonReply(remote.resultsJson());});
 server.on("/api/pair",HTTP_POST,[]{JsonDocument d;if(deserializeJson(d,server.arg("plain"))||!d["address"].is<const char*>()){server.send(400,"text/plain","invalid address");return;}remote.setTarget(d["address"].as<String>());jsonReply("{\"ok\":true}");});
 server.on("/api/forget",HTTP_POST,[]{remote.forget();jsonReply("{\"ok\":true}");});
 server.on("/api/reset-pairing",HTTP_POST,[]{remote.resetPairing();jsonReply("{\"ok\":true}");});
 server.on("/api/mapping",HTTP_GET,[]{jsonReply(mappings.json());});
 server.on("/api/mapping",HTTP_POST,[]{String e;if(!mappings.loadJson(server.arg("plain"),e)){server.send(400,"text/plain",e);return;}jsonReply("{\"ok\":true}");});
 server.on("/api/reset",HTTP_POST,[]{mappings.reset();jsonReply("{\"ok\":true}");});
 server.on("/api/profiles",HTTP_GET,[]{jsonReply(mappings.profilesJson());});
 server.on("/api/profiles/select",HTTP_POST,[]{JsonDocument d;String e;if(deserializeJson(d,server.arg("plain"))){server.send(400,"text/plain","配置格式错误");return;}if(!mappings.selectProfile(d["id"]|"",e)){server.send(400,"text/plain",e);return;}jsonReply("{\"ok\":true}");});
 server.on("/api/profiles/create",HTTP_POST,[]{JsonDocument d;String e,id;if(deserializeJson(d,server.arg("plain"))){server.send(400,"text/plain","配置格式错误");return;}if(!mappings.createProfile(d["name"]|"",id,e)){server.send(400,"text/plain",e);return;}JsonDocument out;out["ok"]=true;out["id"]=id;String s;serializeJson(out,s);jsonReply(s);});
 server.on("/api/profiles/delete",HTTP_POST,[]{JsonDocument d;String e;if(deserializeJson(d,server.arg("plain"))){server.send(400,"text/plain","配置格式错误");return;}if(!mappings.deleteProfile(d["id"]|"",e)){server.send(400,"text/plain",e);return;}jsonReply("{\"ok\":true}");});
 server.on("/api/test-shortcut",HTTP_POST,[]{String action="CUSTOM:CTRL+SHIFT+D";if(server.hasArg("plain")){JsonDocument d;if(!deserializeJson(d,server.arg("plain"))){String requested=d["action"]|"";if(requested.startsWith("CUSTOM:"))action=requested;}}runUsbAction(action);jsonReply("{\"ok\":true}");});
 server.onNotFound([]{server.send(404,"text/plain","Not found");});server.begin();
}
static void handleBootWifiReset(){
 pinMode(0,INPUT_PULLUP);
 if(digitalRead(0)==LOW){
   if(!bootLowSince)bootLowSince=millis();
   if(!bootResetDone&&millis()-bootLowSince>=5000){wifi.forget();bootResetDone=true;appLog("BOOT 长按 5 秒：已清除 Wi-Fi 配置，请松开按键");}
 }else{bootLowSince=0;bootResetDone=false;}
}
static void onRemoteReport(uint16_t page,const uint8_t*d,size_t n){
 Button b=decodeRemoteReport(page,d,n);if(b==Button::UNKNOWN)return;
 if(b==Button::VOICE){
   if(!voiceKeyDown){voiceKeyDown=true;voiceRequest=1;lastEvent=b;}
   return;
 }
 if(b!=Button::NONE){
   if(activeButton!=b){activeButton=b;pressAt=millis();lastRepeat=pressAt;longFired=false;lastEvent=b;buttonLedPulse();}
 // RC003 may emit an empty HID report while its microphone is still held.
 // Do not send ATVV MIC_CLOSE here: the authoritative end signal is ATVV
 // control opcode 0x00, otherwise sustained speech gets cut off.
 }else if(voiceActive||voiceRequest==1||voiceKeyDown){voiceKeyDown=false;}else if(activeButton!=Button::NONE){
   Button released=activeButton;activeButton=Button::NONE;
   if(!longFired)releasedPending=released;
 }
}
static void onVoiceControl(const uint8_t *data,size_t len){
 if(!data||!len)return;
 if(data[0]==0x04)voiceStreamRequest=1;
 else if(data[0]==0x00)voiceStreamRequest=-1;
 else if(data[0]==0x0A&&len>=7){int16_t predictor=(int16_t)(((uint16_t)data[4]<<8)|data[5]);uacMicSync(predictor,(int8_t)data[6]);appLog("ATVV 音频同步包已应用");}
}
void setup(){
 Serial.begin(115200);delay(250);appLog("OSZSO Vibe Coding Gateway v0.4 启动");
 mappings.begin();uacMicInit();usbActionsBegin();uacMicBegin();
 buttonLedBegin();
 wifi.begin();
 setupWeb();remote.onReport(onRemoteReport);remote.onVoiceControl(onVoiceControl);remote.begin();
}
void loop(){
 server.handleClient();wifi.loop();handleBootWifiReset();remote.loop();uacMicLoop();
 if((voiceActive||voiceShortcutHeld||voiceKeyDown)&&remote.state()!="connected"){
   voiceStreamRequest=0;endVoiceSession("遥控器断开");
 }
 int8_t request=voiceRequest;
 if(request==1){
   voiceRequest=0;
   if(!voiceActive&&remote.voiceReady()){
     uacMicReset();
     // Wait for ATVV's stream-start acknowledgement before holding host keys.
     // A microphone-open request alone must not leave a shortcut stuck down.
     voiceActive=remote.startVoice();
     if(!voiceActive)endVoiceSession("音频启动失败");
   }
 }
 int8_t stream=voiceStreamRequest;
 if(stream==1){voiceStreamRequest=0;uacMicReset();voiceActive=true;holdVoiceShortcut();appLog("ATVV 音频流开始");}
 else if(stream==-1){voiceStreamRequest=0;endVoiceSession("遥控语音键松开");appLog("ATVV 音频流结束");}
 Button released=releasedPending;if(released!=Button::NONE){releasedPending=Button::NONE;runUsbAction(mappings.get(released).shortAction);}
 Button b=activeButton;if(b!=Button::NONE){uint32_t now=millis();ButtonMapping m=mappings.get(b);if(!longFired&&now-pressAt>=600){longFired=true;lastRepeat=now;runUsbAction(m.longAction);}else if(longFired&&m.repeat&&now-lastRepeat>=120){lastRepeat=now;runUsbAction(m.longAction);}}
 buttonLedLoop(voiceActive||voiceKeyDown||voiceRequest==1);
 delay(2);
}
