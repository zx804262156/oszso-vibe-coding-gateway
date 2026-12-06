#include "gpt_bridge.h"
#include "app_log.h"
#include <ArduinoJson.h>
#include <Preferences.h>

namespace {
constexpr uint32_t ACTIVE_TTL=900000, FINISHED_TTL=3000;
constexpr size_t MAX_SESSIONS=8;
struct Session {String id,turn;String state="idle";uint32_t updated=0,changedAt=0,ttl=0;bool used=false;};
Session sessions[MAX_SESSIONS];
Preferences prefs;
bool enabled=true;
uint32_t received=0,ignored=0,lastEventAt=0;
String lastEvent="",lastSource="";
const char *names[]={"working","approval","completed","stopped"};
uint32_t colors[]={0x3478ff,0xffae00,0x00dc82,0xff6633};
uint8_t levels[]={18,18,18,18};
GptPattern patterns[4];
int preview=-1;uint32_t previewAt=0,previewTtl=0;
const char *modeNames[]={"breathe","flash","steady","off"};
uint32_t terminalTtl(int i){
  const auto &p=patterns[i];
  if(p.mode==GptMode::FLASH&&!p.repeat)return gptFlashDuration(p);
  return p.durationMs?p.durationMs:ACTIVE_TTL;
}
bool previewActive(){return preview>=0&&uint32_t(millis()-previewAt)<previewTtl;}
void patternJson(JsonObject e,const GptPattern &p){
  e["mode"]=modeNames[(int)p.mode];e["on_ms"]=p.onMs;e["off_ms"]=p.offMs;e["pause_ms"]=p.pauseMs;
  e["period_ms"]=p.periodMs;e["duration_ms"]=p.durationMs;e["count"]=p.count;e["repeat"]=p.repeat;
}
bool parsePattern(JsonVariantConst e,GptPattern &p){
  if(e["mode"].isNull())return true; // Older color-only settings pages preserve patterns.
  const String mode=e["mode"]|"";int found=-1;for(int i=0;i<4;i++)if(mode==modeNames[i])found=i;
  if(found<0||!e["repeat"].is<bool>())return false;
  for(const char *key:{"on_ms","off_ms","pause_ms","period_ms","duration_ms","count"})if(!e[key].is<int>())return false;
  const int on=e["on_ms"],off=e["off_ms"],pause=e["pause_ms"],period=e["period_ms"],duration=e["duration_ms"],count=e["count"];
  if(on<10||on>10000||off<10||off>10000||pause<0||pause>30000||period<200||period>30000||duration<0||duration>600000||count<1||count>30)return false;
  p.mode=(GptMode)found;p.onMs=on;p.offMs=off;p.pauseMs=pause;p.periodMs=period;p.durationMs=duration;p.count=count;p.repeat=e["repeat"];
  return true;
}
int indexOf(const String &state){for(int i=0;i<4;i++)if(state==names[i])return i;return -1;}
bool active(const Session &s,uint32_t now){return s.used&&uint32_t(now-s.updated)<s.ttl;}
Session *selected(){
  Session *best=nullptr;int rank=0;const uint32_t now=millis();
  for(auto &s:sessions){if(!active(s,now))continue;const int r=s.state=="approval"?3:s.state=="working"?2:1;
    if(!best||r>rank||(r==rank&&uint32_t(now-s.updated)<uint32_t(now-best->updated))){best=&s;rank=r;}}
  return best;
}
String colorHex(uint32_t color){char b[8];snprintf(b,sizeof(b),"#%06lX",(unsigned long)color);return String(b);}
bool parseColor(const String &text,uint32_t &out){
  if(text.length()!=7||text[0]!='#')return false;uint32_t color=0;
  for(int i=1;i<7;i++){char c=text[i];int n=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;if(n<0)return false;color=(color<<4)|n;}
  out=color;return true;
}
void status(JsonObject d){
  Session *s=selected();d["enabled"]=enabled;d["state"]=!enabled?"disabled":s?s->state:"idle";
  d["received"]=received;d["ignored"]=ignored;d["lastEvent"]=lastEvent;d["lastSource"]=lastSource;
  d["ageMs"]=received?uint32_t(millis()-lastEventAt):0;d["hasReceived"]=received>0;
  d["source"]=s?s->id:"";d["expiresInMs"]=s?s->ttl-uint32_t(millis()-s->updated):0;
  d["elapsedMs"]=s?uint32_t(millis()-s->changedAt):0;d["preview"]=previewActive();
  d["mcpPath"]="/mcp";d["activeTtlSeconds"]=ACTIVE_TTL/1000;
  JsonObject effects=d["effects"].to<JsonObject>();for(int i=0;i<4;i++){JsonObject e=effects[names[i]].to<JsonObject>();e["color"]=colorHex(colors[i]);e["brightness"]=levels[i];patternJson(e,patterns[i]);}
}
void replyStatus(WebServer &server){JsonDocument d;status(d.to<JsonObject>());String out;serializeJson(d,out);server.send(200,"application/json",out);}
bool event(JsonVariantConst a,String &error){
  if(!a["state"].is<const char*>()||!a["source_id"].is<const char*>()||!a["turn_id"].is<const char*>()||!a["event"].is<const char*>()){error="Missing state/source_id/turn_id/event";return false;}
  const String state=a["state"].as<String>(),id=a["source_id"].as<String>(),turn=a["turn_id"].as<String>(),type=a["event"].as<String>();
  if(indexOf(state)<0||id.length()<1||id.length()>96||turn.length()<1||turn.length()>96){error="Invalid state or identifier";return false;}
  if(type!="start"&&type!="resume"&&type!="approval"&&type!="complete"&&type!="interrupt"){error="Unknown lifecycle event";return false;}
  if((type=="start"||type=="resume")?state!="working":type=="approval"?state!="approval":type=="complete"?state!="completed":state!="stopped"){error="State does not match lifecycle event";return false;}
  Session *slot=nullptr,*freeSlot=nullptr;const uint32_t now=millis();
  for(auto &s:sessions){if(s.used&&s.id==id){slot=&s;break;}if(!freeSlot&&!active(s,now))freeSlot=&s;}
  // Only root prompt submission claims a turn. Subagent/delayed events with a
  // different turn id cannot overwrite a root task or revive a finished turn.
  if(!slot&&type!="start"){ignored++;return true;}
  if(!slot){if(!freeSlot){error="Too many active conversations";return false;}slot=freeSlot;*slot=Session{};slot->used=true;slot->id=id;}
  if(type=="start"&&slot->turn==turn&&(slot->state=="completed"||slot->state=="stopped")){ignored++;return true;}
  if(type!="start"&&(slot->turn!=turn||!active(*slot,now)||slot->state=="completed"||slot->state=="stopped")){ignored++;return true;}
  const bool changed=slot->state!=state||slot->turn!=turn;
  if(changed)slot->changedAt=now;
  slot->turn=turn;slot->state=state;slot->updated=now;slot->ttl=(state=="working"||state=="approval")?ACTIVE_TTL:terminalTtl(indexOf(state));
  received++;lastEventAt=now;lastEvent=type;lastSource=id;
  if(changed)appLog(String("GPT 灯光状态：")+state);
  return true;
}
void rpc(WebServer &server){
  if(server.arg("plain").length()>8192){server.send(413,"text/plain","Request too large");return;}
  JsonDocument request,response;
  const auto parse=deserializeJson(request,server.arg("plain"));
  response["jsonrpc"]="2.0";response["id"]=request["id"];
  auto send=[&](){String out;serializeJson(response,out);server.send(200,"application/json",out);};
  auto fail=[&](int code,const char *message){JsonObject e=response["error"].to<JsonObject>();e["code"]=code;e["message"]=message;send();};
  if(parse){response["id"]=nullptr;fail(-32700,"Parse error");return;}
  if(!request.is<JsonObject>()||request["jsonrpc"]!="2.0"||!request["method"].is<const char*>()){fail(-32600,"Invalid Request");return;}
  const String method=request["method"].as<String>();
  if(request["id"].isNull()){server.send(202,"text/plain","");return;}
  JsonObject result=response["result"].to<JsonObject>();
  if(method=="initialize"){
    const String version=request["params"]["protocolVersion"]|"2025-06-18";
    result["protocolVersion"]=(version=="2025-03-26"||version=="2025-06-18"||version=="2025-11-25")?version:"2025-06-18";
    result["capabilities"]["tools"]["listChanged"]=false;result["serverInfo"]["name"]="oszso-gateway";result["serverInfo"]["version"]="0.5.0";
    result["instructions"]="Indicator light only. Lifecycle hooks report status; do not send chat text, microphone data, approval decisions, or keyboard actions. This tool never approves operations.";
  }else if(method=="ping"){
  }else if(method=="tools/list"){
    JsonArray tools=result["tools"].to<JsonArray>();
    JsonObject tool=tools.add<JsonObject>();tool["name"]="set_status";tool["description"]="Report a root conversation lifecycle event to its physical indicator light. Does not approve actions or send keyboard input.";
    JsonObject schema=tool["inputSchema"].to<JsonObject>();schema["type"]="object";schema["additionalProperties"]=false;
    JsonObject props=schema["properties"].to<JsonObject>();
    JsonObject p=props["state"].to<JsonObject>();p["type"]="string";JsonArray e=p["enum"].to<JsonArray>();for(const auto name:names)e.add(name);
    for(const char *key:{"source_id","turn_id","event"})props[key]["type"]="string";
    JsonArray required=schema["required"].to<JsonArray>();for(const char *key:{"state","source_id","turn_id","event"})required.add(key);
    tool["annotations"]["readOnlyHint"]=false;tool["annotations"]["destructiveHint"]=false;tool["annotations"]["idempotentHint"]=true;tool["annotations"]["openWorldHint"]=false;
    tool=tools.add<JsonObject>();tool["name"]="get_status";tool["description"]="Read physical indicator configuration and last received lifecycle state.";tool["inputSchema"]["type"]="object";tool["inputSchema"]["properties"].to<JsonObject>();tool["annotations"]["readOnlyHint"]=true;
  }else if(method=="tools/call"){
    const String name=request["params"]["name"]|"";String text;
    if(name=="set_status"){
      String error;if(!event(request["params"]["arguments"],error)){result["isError"]=true;text=error;}else{text="{}";result["isError"]=false;}
    }else if(name=="get_status"){JsonDocument d;status(d.to<JsonObject>());serializeJson(d,text);result["isError"]=false;}
    else{response.remove("result");fail(-32602,"Unknown tool");return;}
    JsonObject content=result["content"].to<JsonArray>().add<JsonObject>();content["type"]="text";content["text"]=text;
  }else{response.remove("result");fail(-32601,"Method not found");return;}
  send();
}
}

GptLight gptBridgeLight(){
  if(enabled&&previewActive())return {names[preview],colors[preview],levels[preview],patterns[preview],uint32_t(millis()-previewAt)};
  if(!enabled)return {"idle",0,0};Session *s=selected();if(!s)return {"idle",0,0};const int i=indexOf(s->state);
  return {names[i],colors[i],levels[i],patterns[i],uint32_t(millis()-s->changedAt)};
}
void gptBridgeBegin(WebServer &server){
  prefs.begin("oszso-gpt",false);enabled=prefs.getBool("enabled",true);
  patterns[0].mode=GptMode::BREATHE;patterns[0].repeat=true;
  patterns[1].count=2;patterns[1].onMs=160;patterns[1].offMs=160;patterns[1].pauseMs=960;patterns[1].repeat=true;
  patterns[3].count=5;patterns[3].onMs=300;patterns[3].offMs=300;
  for(int i=0;i<4;i++){const String c=String("c")+i,l=String("l")+i;colors[i]=prefs.getUInt(c.c_str(),colors[i])&0xffffff;levels[i]=constrain(prefs.getUChar(l.c_str(),18),0,64);}
  for(int i=0;i<4;i++){const String key=String("pattern")+i;JsonDocument d;if(!deserializeJson(d,prefs.getString(key.c_str(),"{}"))){GptPattern p=patterns[i];if(parsePattern(d.as<JsonVariantConst>(),p))patterns[i]=p;}}
  server.on("/mcp",HTTP_POST,[&server]{rpc(server);});
  server.on("/mcp",HTTP_GET,[&server]{server.sendHeader("Allow","POST, DELETE");server.send(405,"text/plain","SSE not provided; use Streamable HTTP POST");});
  server.on("/mcp",HTTP_DELETE,[&server]{server.send(200,"application/json","{}");});
  server.on("/api/gpt",HTTP_GET,[&server]{replyStatus(server);});
  server.on("/api/gpt/config",HTTP_POST,[&server]{
    JsonDocument d;if(deserializeJson(d,server.arg("plain"))||!d["enabled"].is<bool>()){server.send(400,"text/plain","Invalid config");return;}
    uint32_t nextColors[4];uint8_t nextLevels[4];GptPattern nextPatterns[4];
    for(int i=0;i<4;i++){JsonVariantConst e=d["effects"][names[i]];int level=e["brightness"]|-1;nextPatterns[i]=patterns[i];if(!e["color"].is<const char*>()||!parseColor(e["color"].as<String>(),nextColors[i])||level<0||level>64||!parsePattern(e,nextPatterns[i])){server.send(400,"text/plain","Invalid color, brightness, mode or timing");return;}nextLevels[i]=level;}
    const bool on=d["enabled"];if(enabled!=on)prefs.putBool("enabled",on);enabled=on;
    for(int i=0;i<4;i++){const String c=String("c")+i,l=String("l")+i;if(colors[i]!=nextColors[i])prefs.putUInt(c.c_str(),nextColors[i]);if(levels[i]!=nextLevels[i])prefs.putUChar(l.c_str(),nextLevels[i]);colors[i]=nextColors[i];levels[i]=nextLevels[i];}
    for(int i=0;i<4;i++){JsonDocument p;patternJson(p.to<JsonObject>(),nextPatterns[i]);String json;serializeJson(p,json);const String key=String("pattern")+i;if(prefs.getString(key.c_str(),"")!=json)prefs.putString(key.c_str(),json);patterns[i]=nextPatterns[i];}
    const uint32_t now=millis();for(auto &s:sessions)if(active(s,now)){s.changedAt=now;if(s.state=="completed"||s.state=="stopped"){s.updated=now;s.ttl=terminalTtl(indexOf(s.state));}}
    preview=-1;
    replyStatus(server);
  });
  server.on("/api/gpt/preview",HTTP_POST,[&server]{
    JsonDocument d;if(deserializeJson(d,server.arg("plain"))){server.send(400,"text/plain","Invalid preview");return;}
    const String state=d["state"]|"";if(state=="cancel"){preview=-1;replyStatus(server);return;}
    const int i=indexOf(state);if(i<0||!enabled){server.send(400,"text/plain","Enable GPT lights and choose a state");return;}
    preview=i;previewAt=millis();const auto &p=patterns[i];previewTtl=(p.mode==GptMode::FLASH&&!p.repeat)?gptFlashDuration(p):p.mode==GptMode::BREATHE?p.periodMs*2:3000;
    previewTtl=constrain(previewTtl,200,30000);replyStatus(server);
  });
}
