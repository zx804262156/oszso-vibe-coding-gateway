#include "app_log.h"
#include <ArduinoJson.h>

static String lines[36];
static uint8_t nextLine=0,count=0;
void appLog(const String &m){String line=String(millis()/1000)+"s  "+m;Serial.println(line);lines[nextLine]=line;nextLine=(nextLine+1)%36;if(count<36)count++;}
String appLogJson(){JsonDocument d;JsonArray a=d.to<JsonArray>();uint8_t start=(nextLine+36-count)%36;for(uint8_t i=0;i<count;i++)a.add(lines[(start+i)%36]);String out;serializeJson(d,out);return out;}
