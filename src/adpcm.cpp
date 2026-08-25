#include "adpcm.h"

// Standard IMA/DVI ADPCM 89-entry step table.  The 18th value is 118
// (not 116); a wrong table desynchronizes the predictor on real speech.
static const int16_t steps[89]={7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
static const int8_t indexDelta[16]={-1,-1,-1,-1,2,4,6,8,-1,-1,-1,-1,2,4,6,8};
void adpcmReset(AdpcmState &s){s.predictor=0;s.stepIndex=0;}
void adpcmSync(AdpcmState &s,int16_t predictor,int8_t stepIndex){s.predictor=predictor;s.stepIndex=stepIndex<0?0:(stepIndex>88?88:stepIndex);}
static int16_t decodeNibble(uint8_t n,AdpcmState&s){int step=steps[s.stepIndex],diff=step>>3;if(n&4)diff+=step;if(n&2)diff+=step>>1;if(n&1)diff+=step>>2;int v=s.predictor+((n&8)?-diff:diff);if(v>32767)v=32767;if(v<-32768)v=-32768;s.predictor=v;int i=s.stepIndex+indexDelta[n];s.stepIndex=i<0?0:(i>88?88:i);return s.predictor;}
size_t adpcmDecode(const uint8_t*in,size_t n,int16_t*out,AdpcmState&s){if(!in||!out)return 0;for(size_t i=0;i<n;i++){out[i*2]=decodeNibble(in[i]>>4,s);out[i*2+1]=decodeNibble(in[i]&15,s);}return n*2;}
