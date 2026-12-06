#include "wifi_manager.h"
#include <WiFi.h>
#include <Preferences.h>
#include <ArduinoJson.h>

static Preferences wifiPrefs;
static constexpr char AP_NAME[]="OSZSO-VibeCoding";
static constexpr char AP_PASSWORD[]="123456789";

void WifiManager::begin(){
  wifiPrefs.begin("mi-wifi",false);
  savedSsid=wifiPrefs.isKey("ssid")?wifiPrefs.getString("ssid",""):"";
  savedPassword=wifiPrefs.isKey("pass")?wifiPrefs.getString("pass",""):"";
  WiFi.mode(WIFI_AP_STA);WiFi.setAutoReconnect(true);WiFi.softAP(AP_NAME,AP_PASSWORD);
  Serial.printf("Config AP: %s / http://%s\n",AP_NAME,WiFi.softAPIP().toString().c_str());
  if(savedSsid.length())connectSaved();
}
void WifiManager::connectSaved(){
  if(!savedSsid.length())return;WiFi.disconnect(false,false);WiFi.begin(savedSsid.c_str(),savedPassword.c_str());connecting=true;connectStarted=millis();lastAttempt=connectStarted;Serial.printf("Wi-Fi connecting: %s\n",savedSsid.c_str());
}
void WifiManager::loop(){
  const bool connected=WiFi.status()==WL_CONNECTED;
  if(connected){if(!wasConnected||connecting)Serial.printf("Wi-Fi connected: %s\n",WiFi.localIP().toString().c_str());wasConnected=true;connecting=false;return;}
  if(wasConnected){wasConnected=false;Serial.println("Wi-Fi disconnected; automatic reconnect enabled");}
  if(connecting&&millis()-connectStarted>15000){connecting=false;Serial.println("Wi-Fi connection timed out; configuration AP remains available");}
  if(savedSsid.length()&&!connecting&&millis()-lastAttempt>=15000){lastAttempt=millis();connectStarted=lastAttempt;connecting=true;WiFi.begin(savedSsid.c_str(),savedPassword.c_str());Serial.println("Wi-Fi reconnecting");}
}
void WifiManager::scan(){if(WiFi.scanComplete()==WIFI_SCAN_RUNNING)return;WiFi.scanDelete();lastScan=-2;WiFi.scanNetworks(true,true);}
String WifiManager::networksJson() const {
  int count=WiFi.scanComplete();JsonDocument d;JsonArray a=d.to<JsonArray>();if(count>=0)for(int i=0;i<count;i++){JsonObject x=a.add<JsonObject>();x["ssid"]=WiFi.SSID(i);x["rssi"]=WiFi.RSSI(i);x["secure"]=WiFi.encryptionType(i)!=WIFI_AUTH_OPEN;}String out;serializeJson(d,out);return out;
}
String WifiManager::statusJson() const {
  JsonDocument d;d["apSsid"]=AP_NAME;d["apIp"]=WiFi.softAPIP().toString();d["savedSsid"]=savedSsid;d["connecting"]=connecting;d["connected"]=WiFi.status()==WL_CONNECTED;d["ip"]=WiFi.status()==WL_CONNECTED?WiFi.localIP().toString():"";String out;serializeJson(d,out);return out;
}
bool WifiManager::configure(const String &ssid,const String &password,String &error){
  if(!ssid.length()){error="Wi-Fi 名称不能为空";return false;}if(password.length()&&password.length()<8){error="Wi-Fi 密码至少 8 位";return false;}
  savedSsid=ssid;savedPassword=password;wifiPrefs.putString("ssid",savedSsid);wifiPrefs.putString("pass",savedPassword);connectSaved();return true;
}
void WifiManager::forget(){savedSsid="";savedPassword="";wifiPrefs.clear();WiFi.disconnect(false,false);connecting=false;wasConnected=false;}
