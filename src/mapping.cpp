#include "mapping.h"
#include <Preferences.h>
static Preferences prefs;

static String profileKey(const String &id){ return String("map")+id.substring(1); }

// VOICE is a press-to-talk control, not a short/long-press gesture. Migrate
// legacy settings saved in the long-press slot without changing other keys.
static void normalizeVoiceMapping(ButtonMapping &voice){
  if((!voice.shortAction.length()||voice.shortAction=="NONE")&&voice.longAction.startsWith("CUSTOM:"))voice.shortAction=voice.longAction;
  voice.longAction="NONE";voice.repeat=false;
}

void MappingStore::defaults() {
  for (auto &m:map) m={"NONE","NONE",false};
  map[(int)Button::UP].shortAction="KEY_UP";
  map[(int)Button::DOWN].shortAction="KEY_DOWN";
  map[(int)Button::LEFT].shortAction="KEY_LEFT";
  map[(int)Button::RIGHT].shortAction="KEY_RIGHT";
  map[(int)Button::OK].shortAction="KEY_ENTER";
  map[(int)Button::BACK].shortAction="KEY_ESC";
  map[(int)Button::HOME].shortAction="KEY_HOME";
  map[(int)Button::MENU].shortAction="KEY_MENU";
  map[(int)Button::VOL_UP]={"MEDIA_VOL_UP","MEDIA_VOL_UP",true};
  map[(int)Button::VOL_DOWN]={"MEDIA_VOL_DOWN","MEDIA_VOL_DOWN",true};
  map[(int)Button::POWER].shortAction="MEDIA_PLAY_PAUSE";
  map[(int)Button::TV].shortAction="CHORD_GUI_P";
  map[(int)Button::VOICE].shortAction="CUSTOM:CTRL+SHIFT+D";
}
int MappingStore::profileIndex(const String &id) const { for(uint8_t i=0;i<profileCount;i++)if(profiles[i].id==id)return i; return -1; }
void MappingStore::persistProfiles(){
  JsonDocument d; d["active"]=activeProfile; JsonArray a=d["profiles"].to<JsonArray>();
  for(uint8_t i=0;i<profileCount;i++){JsonObject p=a.add<JsonObject>();p["id"]=profiles[i].id;p["name"]=profiles[i].name;}
  String s;serializeJson(d,s);prefs.putString("profile_meta",s);prefs.putString("profile_active",activeProfile);
}
void MappingStore::loadProfile(const String &id){
  defaults(); String s=prefs.getString(profileKey(id).c_str(),""); String e;
  if(s.length()) { JsonDocument d; if(!deserializeJson(d,s)){JsonObject o=d["buttons"];if(!o.isNull())for(JsonPair kv:o){Button b=buttonFromName(kv.key().c_str());if(b!=Button::UNKNOWN&&b!=Button::NONE){map[(int)b].shortAction=kv.value()["short"]|"NONE";map[(int)b].longAction=kv.value()["long"]|"NONE";map[(int)b].repeat=kv.value()["repeat"]|false;}}} }
  normalizeVoiceMapping(map[(int)Button::VOICE]);
  activeProfile=id; persist();
}
void MappingStore::begin(){
  prefs.begin("mi-gateway",false); defaults(); profileCount=0;
  String meta=prefs.getString("profile_meta",""); JsonDocument d;
  if(meta.length()&&!deserializeJson(d,meta)&&d["profiles"].is<JsonArray>()){
    for(JsonObject p:d["profiles"].as<JsonArray>()){if(profileCount>=MAX_PROFILES)break;String id=p["id"]|"";String name=p["name"]|"";if(id.length()&&name.length()){profiles[profileCount++]={id,name};}}
    activeProfile=d["active"]|prefs.getString("profile_active","p0");
  }
  if(!profileCount){
    profiles[0]={"p0","Vibe Coding"};profileCount=1;activeProfile="p0";
    String old=prefs.getString("mapping","");if(old.length()){String e;loadJson(old,e);}else{persist();}
    persistProfiles();
  } else if(profileIndex(activeProfile)<0) activeProfile=profiles[0].id;
  loadProfile(activeProfile);
}
ButtonMapping MappingStore::get(Button b) const { uint8_t i=(uint8_t)b; return i<(uint8_t)Button::UNKNOWN?map[i]:ButtonMapping{"NONE","NONE",false}; }
String MappingStore::json() const {
  JsonDocument d; d["longPressMs"]=600;
  JsonObject o=d["buttons"].to<JsonObject>();
  for(uint8_t i=1;i<(uint8_t)Button::UNKNOWN;i++){ JsonObject x=o[buttonName((Button)i)].to<JsonObject>(); x["short"]=map[i].shortAction; x["long"]=map[i].longAction; x["repeat"]=map[i].repeat; }
  String s; serializeJson(d,s); return s;
}
bool MappingStore::loadJson(const String &s,String &error){
  JsonDocument d; auto err=deserializeJson(d,s); if(err){error=err.c_str();return false;}
  JsonObject o=d["buttons"]; if(o.isNull()){error="缺少 buttons";return false;}
  for(JsonPair kv:o){ Button b=buttonFromName(kv.key().c_str()); if(b==Button::UNKNOWN||b==Button::NONE)continue; map[(int)b].shortAction=kv.value()["short"]|"NONE"; map[(int)b].longAction=kv.value()["long"]|"NONE"; map[(int)b].repeat=kv.value()["repeat"]|false; }
  normalizeVoiceMapping(map[(int)Button::VOICE]);
  persist(); return true;
}
void MappingStore::persist(){String s=json();prefs.putString(profileKey(activeProfile).c_str(),s);prefs.putString("mapping",s);}
void MappingStore::reset(){defaults();persist();}
String MappingStore::profilesJson() const {
  JsonDocument d;d["active"]=activeProfile;JsonArray a=d["profiles"].to<JsonArray>();
  for(uint8_t i=0;i<profileCount;i++){JsonObject p=a.add<JsonObject>();p["id"]=profiles[i].id;p["name"]=profiles[i].name;}
  String s;serializeJson(d,s);return s;
}
bool MappingStore::selectProfile(const String &id,String &error){int i=profileIndex(id);if(i<0){error="配置文件不存在";return false;}persist();loadProfile(id);persistProfiles();return true;}
bool MappingStore::createProfile(const String &name,String &id,String &error){
  String n=name; n.trim(); if(n.length()<1||n.length()>24){error="名称长度需为 1-24 个字符";return false;} if(profileCount>=MAX_PROFILES){error="最多保存 4 个配置文件";return false;}
  for(uint8_t i=0;i<profileCount;i++)if(profiles[i].name==n){error="配置文件名称已存在";return false;}
  uint8_t next=0;do{id="p"+String(next++);}while(profileIndex(id)>=0);
  profiles[profileCount++]={id,n};persist();activeProfile=id;persistProfiles();loadProfile(id);return true;
}
bool MappingStore::deleteProfile(const String &id,String &error){
  int i=profileIndex(id);if(i<0){error="配置文件不存在";return false;}if(profileCount<=1){error="至少保留一个配置文件";return false;}
  if(id=="p0"){error="默认配置文件不能删除";return false;}
  prefs.remove(profileKey(id).c_str());for(uint8_t j=i;j+1<profileCount;j++)profiles[j]=profiles[j+1];profileCount--;if(activeProfile==id){activeProfile=profiles[0].id;loadProfile(activeProfile);}persistProfiles();return true;
}
