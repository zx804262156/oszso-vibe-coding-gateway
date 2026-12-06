#pragma once
#include <stdint.h>

enum class GptMode : uint8_t { BREATHE, FLASH, STEADY, OFF };
struct GptPattern {
  GptMode mode=GptMode::FLASH;
  uint32_t onMs=200,offMs=300,pauseMs=0,periodMs=2000,durationMs=3000;
  uint8_t count=6;
  bool repeat=false;
};
inline uint32_t gptFlashDuration(const GptPattern &p){return uint32_t(p.count)*(p.onMs+p.offMs);}
inline uint8_t gptPatternLevel(const GptPattern &p,uint8_t level,uint32_t elapsed){
  if(p.mode==GptMode::OFF)return 0;
  if(p.mode==GptMode::STEADY)return level;
  if(p.mode==GptMode::BREATHE){
    const uint32_t phase=((elapsed/30)*30)%p.periodMs;
    const uint32_t ramp=phase<=p.periodMs/2?phase:p.periodMs-phase;
    return uint32_t(level)*ramp/(p.periodMs/2);
  }
  const uint32_t group=gptFlashDuration(p);
  if(!p.repeat&&elapsed>=group)return 0;
  const uint32_t phase=p.repeat?elapsed%(group+p.pauseMs):elapsed;
  return phase<group&&phase%(p.onMs+p.offMs)<p.onMs?level:0;
}
