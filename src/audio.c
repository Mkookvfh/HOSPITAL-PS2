#include "audio.h"
#include "game.h"
#include "sim.h"
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <audsrv.h>
#include "audsrv_irx.h"

/* Entirely procedural mono audio: no external sound assets. */
#define SAMPLE_RATE 22050u
static int audio=0;
static short pcm[512] __attribute__((aligned(64)));
static unsigned int tonePhase=0,humPhase=0;
static unsigned int toneStep=0,humStep=0;
static int toneLeft=0,toneLength=0,toneVolume=0;
static int ambientLevel=0;

static unsigned int step_for(unsigned int hz){
 return (hz*65536u)/SAMPLE_RATE;
}
void audio_init(void){
 int result=-1;
 if(SifLoadModule("rom0:LIBSD",0,NULL)<0)return;
 if(SifExecModuleBuffer(audsrv_irx,sizeof(audsrv_irx),0,NULL,&result)<0 || result<0)return;
 if(audsrv_init()!=0)return;
 struct audsrv_fmt_t fmt;fmt.freq=SAMPLE_RATE;fmt.bits=16;fmt.channels=1;
 if(audsrv_set_format(&fmt)!=0)return;
 audsrv_set_volume(35);audio=1;
}

/* Short two-note signatures make actions distinguishable without samples. */
void audio_event(int event){
 if(!audio)return;
 unsigned int f1=660,f2=880;int ms=95,vol=2300;
 switch(event){
 case AUDIO_BUILD:    f1=740;f2=990;ms=115;break;
 case AUDIO_DEMOLISH: f1=390;f2=260;ms=145;break;
 case AUDIO_HIRE:     f1=520;f2=780;ms=150;break;
 case AUDIO_SAVE:     f1=880;f2=1175;ms=175;break;
 case AUDIO_ERROR:    f1=185;f2=155;ms=190;vol=2600;break;
 case AUDIO_CURED:    f1=784;f2=1175;ms=220;break;
 case AUDIO_ARRIVE:   f1=620;f2=0;ms=65;vol=1300;break;
 case AUDIO_LEAVE:    f1=440;f2=330;ms=90;vol=1200;break;
 default: return;
 }
 tonePhase=0;toneStep=step_for(f1);toneLeft=(SAMPLE_RATE*ms)/1000;
 toneLength=toneLeft;toneVolume=vol;
 /* Second note is selected halfway through the sound. */
 if(f2)toneStep=(toneStep&0xffff0000u)|(f2&0xffffu);
}
void audio_beep(void){audio_event(AUDIO_ERROR);}

void audio_tick(void){
 if(!audio || audsrv_available()<(int)sizeof(pcm))return;
 int patients=active_patients();
 int target=patients>8?8:patients;
 ambientLevel+=(target*110-ambientLevel)/16;
 unsigned int humHz=48u+(unsigned int)(ambientLevel/110)*3u;
 humStep=step_for(humHz);
 for(int i=0;i<512;i++){
  int sample=0;
  /* Gentle low square-wave hum, kept quiet under gameplay tones. */
  humPhase+=humStep;
  sample+=(humPhase&0x8000u)?105:-105;
  if(toneLeft>0){
   int elapsed=toneLength-toneLeft;
   if(elapsed>toneLength/2)toneStep=step_for((toneStep&0xffffu)==0?660u:
      /* frequency pair encoded below by the event's phase-independent step */
      (toneStep>>16));
   tonePhase+=toneStep;
   int envelope=toneLeft<180? toneLeft* toneVolume/180:toneVolume;
   sample+=(tonePhase&0x8000u)?envelope:-envelope;
   toneLeft--;
  }
  if(sample>32767)sample=32767;if(sample< -32768)sample=-32768;
  pcm[i]=(short)sample;
 }
 audsrv_play_audio((const char *)pcm,sizeof(pcm));
}
