#include "uac_mic.h"
#include "adpcm.h"
#include <Arduino.h>
#include <USBAudioCard.h>
#include <freertos/queue.h>

static USBAudioCard *audioCard=nullptr;
static AdpcmState decoder={};
static int16_t pcm[512];
static volatile uint32_t packets=0;
static volatile uint32_t dropped=0;
static volatile uint32_t usbShortWrites=0;
static bool audioStarted=false;
struct AudioFrame { uint16_t length; uint8_t data[160]; };
static QueueHandle_t audioQueue=nullptr;

void uacMicInit(){if(audioCard)return;audioCard=new USBAudioCard(16000,UAC_BPS_16,UAC_SPK_NONE,UAC_MIC_MONO);audioQueue=xQueueCreate(12,sizeof(AudioFrame));adpcmReset(decoder);Serial.println("UAC microphone registered: 16 kHz mono");}
void uacMicBegin(){if(audioCard)audioStarted=audioCard->begin();}
bool uacMicReady(){return audioCard!=nullptr && audioStarted;}
uint32_t uacMicSampleRate(){return audioCard?audioCard->sampleRate():0;}
uint8_t uacMicBitsPerSample(){return audioCard?(uint8_t)audioCard->bitsPerSample():0;}
uint8_t uacMicChannels(){return audioCard&&audioCard->micChannels()==UAC_MIC_MONO?1:0;}
void uacMicReset(){adpcmReset(decoder);if(audioQueue)xQueueReset(audioQueue);}
void uacMicSync(int16_t predictor,int8_t stepIndex){if(audioQueue)xQueueReset(audioQueue);adpcmSync(decoder,predictor,stepIndex);}
void uacMicFeedAdpcm(const uint8_t*d,size_t n){if(!audioCard||!d||!n)return;if(n>sizeof(pcm)/4)n=sizeof(pcm)/4;size_t samples=adpcmDecode(d,n,pcm,decoder);uint16_t bytes=(uint16_t)(samples*sizeof(int16_t));if(audioCard->write(pcm,bytes)!=bytes)usbShortWrites++;packets++;}
void uacMicQueueAdpcm(const uint8_t*d,size_t n){if(!audioQueue||!d||!n)return;AudioFrame f;f.length=n>sizeof(f.data)?sizeof(f.data):n;memcpy(f.data,d,f.length);if(xQueueSend(audioQueue,&f,0)!=pdTRUE)dropped++;}
void uacMicLoop(){if(!audioQueue)return;AudioFrame f;for(uint8_t i=0;i<4&&xQueueReceive(audioQueue,&f,0)==pdTRUE;i++)uacMicFeedAdpcm(f.data,f.length);}
uint32_t uacMicPackets(){return packets;}
uint32_t uacMicDroppedPackets(){return dropped;}
uint32_t uacMicUsbShortWrites(){return usbShortWrites;}
uint8_t uacMicQueueDepth(){return audioQueue?(uint8_t)uxQueueMessagesWaiting(audioQueue):0;}
