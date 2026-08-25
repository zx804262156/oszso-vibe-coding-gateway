#include "hid_report_parser.h"

static uint32_t readLE(const uint8_t *p, uint8_t n) {
  uint32_t v = 0; for (uint8_t i = 0; i < n; ++i) v |= (uint32_t)p[i] << (8*i); return v;
}
bool HidReportParser::parse(const uint8_t *d, size_t n) {
  reports.clear(); uint16_t page=0, size=0, count=0; uint8_t id=0; size_t p=0;
  while (p < n) {
    uint8_t x=d[p];
    if (x==0xfe) { if (p+2>=n) return false; p += 3+d[p+1]; continue; }
    uint8_t z=x&3; z=z==3?4:z; if (p+1+z>n) return false;
    uint8_t type=(x>>2)&3, tag=(x>>4)&15; uint32_t v=readLE(d+p+1,z);
    if (type==1) { if(tag==0) page=v; else if(tag==7) size=v; else if(tag==8) id=v; else if(tag==9) count=v; }
    else if(type==0 && tag==8) {
      bool found=false; for(auto &r:reports) if(r.id==id && r.page==page){r.bits+=size*count;found=true;break;}
      if(!found) reports.push_back({id,page,(uint16_t)(size*count)});
    }
    p += 1+z;
  }
  return true;
}
uint16_t HidReportParser::pageFor(uint8_t id) const {
  for (const auto &r:reports) if(r.id==id) return r.page; return 0;
}

