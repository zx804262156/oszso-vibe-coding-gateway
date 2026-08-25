#include "mapping.h"
#include <Preferences.h>
static Preferences prefs;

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
}
void MappingStore::begin(){ prefs.begin("mi-gateway",false); defaults(); String s=prefs.isKey("mapping")?prefs.getString("mapping",""):""; String e; if(s.length()) loadJson(s,e); }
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
  persist(); return true;
}
void MappingStore::persist(){prefs.putString("mapping",json());}
void MappingStore::reset(){defaults();persist();}
