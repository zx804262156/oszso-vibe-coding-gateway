#include "button_led.h"
#include "app_log.h"
#include <ArduinoJson.h>
#include <Preferences.h>
#include <atomic>
#include <esp32-hal-rgb-led.h>
#include "gpt_bridge.h"

namespace {
Preferences prefs;
std::atomic<bool> pulsePending{false};
constexpr uint32_t KEY_PULSE_MS=160, TEST_BLUE_MS=350, TEST_TOTAL_MS=1000;
uint8_t ledPin=48,testMode=0;
struct Effect {uint32_t color;uint8_t brightness;};
Effect voiceEffect{0x00ff00,18},keyEffect{0x0000ff,18};
bool enabled=true,pulseActive=false,testActive=false,voiceOn=false;
uint32_t pulseAt=0,testAt=0;
uint32_t displayedPixel=0;
const char *state="off";

bool validPin(int pin){return pin==48||pin==38;}
void display(const Effect &effect,bool force=false){
  const uint8_t red=(((effect.color>>16)&255)*effect.brightness+127)/255;
  const uint8_t green=(((effect.color>>8)&255)*effect.brightness+127)/255;
  const uint8_t blue=((effect.color&255)*effect.brightness+127)/255;
  const uint32_t pixel=(uint32_t(red)<<16)|(uint32_t(green)<<8)|blue;
  if(!force&&displayedPixel==pixel)return;
  // Arduino's RGB driver uses the RMT peripheral, without disabling interrupts
  // for WS2812 timing. Send only on transitions, not on every audio-loop tick.
  rgbLedWrite(ledPin,red,green,blue);
  displayedPixel=pixel;
}
constexpr Effect OFF{0,0};
void writeEffectJson(JsonObject object,const Effect &effect){
  char color[8];snprintf(color,sizeof(color),"#%06lX",(unsigned long)effect.color);
  object["color"]=color;object["brightness"]=effect.brightness;
}
bool readEffect(JsonVariantConst value,Effect &effect){
  if(!value.is<JsonObjectConst>()||!value["color"].is<const char*>()||!value["brightness"].is<int>())return false;
  const String color=value["color"].as<String>();const int level=value["brightness"];
  if(color.length()!=7||color[0]!='#'||level<0||level>64)return false;
  uint32_t rgb=0;
  for(int i=1;i<7;i++){
    const char c=color[i];int digit=-1;
    if(c>='0'&&c<='9')digit=c-'0';else if(c>='a'&&c<='f')digit=c-'a'+10;else if(c>='A'&&c<='F')digit=c-'A'+10;
    if(digit<0)return false;rgb=(rgb<<4)|digit;
  }
  effect={rgb,(uint8_t)level};return true;
}
}

void buttonLedBegin(){
  prefs.begin("oszso-led",false);
  const int savedPin=prefs.getUChar("pin",48);
  ledPin=validPin(savedPin)?savedPin:48;
  // Keep the previous shared brightness when upgrading from the first LED build.
  const uint8_t oldLevel=constrain(prefs.getUChar("level",18),1,64);
  voiceEffect={prefs.getUInt("vcolor",0x00ff00)&0xffffff,(uint8_t)constrain(prefs.getUChar("vlevel",oldLevel),0,64)};
  keyEffect={prefs.getUInt("kcolor",0x0000ff)&0xffffff,(uint8_t)constrain(prefs.getUChar("klevel",oldLevel),0,64)};
  enabled=prefs.getBool("enabled",true);
  display(OFF,true);
  appLog(String("按键指示灯：WS2812 / GPIO")+String(ledPin)+(enabled?" / 已启用":" / 已关闭"));
}

void buttonLedPulse(){pulsePending.store(true,std::memory_order_relaxed);}

void buttonLedLoop(bool voiceActive){
  const uint32_t now=millis();voiceOn=voiceActive;
  if(pulsePending.exchange(false,std::memory_order_relaxed)){pulseActive=true;pulseAt=now;testActive=false;}
  if(pulseActive&&uint32_t(now-pulseAt)>=KEY_PULSE_MS)pulseActive=false;
  if(!enabled){pulseActive=false;testActive=false;state="off";display(OFF);return;}
  // Voice takes precedence; never show a leftover key flash after speech ends.
  if(voiceActive){pulseActive=false;testActive=false;state="voice";display(voiceEffect);return;}
  if(pulseActive){state="key";display(keyEffect);return;}
  if(testActive){
    const uint32_t elapsed=now-testAt;
    const uint32_t duration=testMode==2?KEY_PULSE_MS:TEST_TOTAL_MS;
    if(elapsed<duration){state="test";display(testMode==1?voiceEffect:testMode==2?keyEffect:elapsed<TEST_BLUE_MS?keyEffect:voiceEffect);return;}
    testActive=false;
  }
  const GptLight gpt=gptBridgeLight();
  if(strcmp(gpt.state,"idle")==0){state="off";display(OFF);return;}
  state=gpt.state;Effect effect{gpt.color,gptPatternLevel(gpt.pattern,gpt.brightness,gpt.elapsedMs)};
  display(effect);
}

String buttonLedJson(){
  JsonDocument d;d["enabled"]=enabled;d["pin"]=ledPin;d["state"]=state;d["pixel"]=displayedPixel;
  // Retain the legacy field so an already-open old page can still load settings.
  d["brightness"]=voiceEffect.brightness;
  writeEffectJson(d["voice"].to<JsonObject>(),voiceEffect);
  writeEffectJson(d["key"].to<JsonObject>(),keyEffect);
  String out;serializeJson(d,out);return out;
}

bool buttonLedConfigure(const String &json,String &error){
  JsonDocument d;
  if(deserializeJson(d,json)||!d["enabled"].is<bool>()||!d["pin"].is<int>()){
    error="指示灯配置格式错误";return false;
  }
  const int pin=d["pin"];
  if(!validPin(pin)){error="板载灯仅支持选择 GPIO48 或 GPIO38";return false;}
  Effect newVoice=voiceEffect,newKey=keyEffect;
  if(!d["voice"].isNull()||!d["key"].isNull()){
    if(!readEffect(d["voice"],newVoice)||!readEffect(d["key"],newKey)){error="请分别设置语音灯和按键灯的 #RRGGBB 颜色、0–64 亮度";return false;}
  }else{
    // Compatibility with the original single-brightness settings page.
    if(!d["brightness"].is<int>()){error="缺少指示灯颜色与亮度设置";return false;}
    const int level=d["brightness"];if(level<0||level>64){error="亮度范围为 0–64";return false;}
    newVoice.brightness=newKey.brightness=(uint8_t)level;
  }
  const bool on=d["enabled"];
  if(pin!=ledPin){display(OFF,true);ledPin=pin;display(OFF,true);}
  if(enabled!=on)prefs.putBool("enabled",on);
  if(prefs.getUChar("pin",48)!=pin)prefs.putUChar("pin",pin);
  if(!prefs.isKey("vcolor")||voiceEffect.color!=newVoice.color)prefs.putUInt("vcolor",newVoice.color);
  if(!prefs.isKey("kcolor")||keyEffect.color!=newKey.color)prefs.putUInt("kcolor",newKey.color);
  if(!prefs.isKey("vlevel")||voiceEffect.brightness!=newVoice.brightness)prefs.putUChar("vlevel",newVoice.brightness);
  if(!prefs.isKey("klevel")||keyEffect.brightness!=newKey.brightness)prefs.putUChar("klevel",newKey.brightness);
  enabled=on;voiceEffect=newVoice;keyEffect=newKey;pulseActive=false;testActive=false;
  buttonLedLoop(voiceOn);
  return true;
}

bool buttonLedTest(const String &target){
  if(!enabled||voiceOn||(target!="both"&&target!="voice"&&target!="key"))return false;
  testMode=target=="voice"?1:target=="key"?2:0;
  testAt=millis();testActive=true;pulseActive=false;
  buttonLedLoop(false);return true;
}
