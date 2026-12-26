#include "audio.h"
#include "game.h"
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <audsrv.h>
#include "audsrv_irx.h"
/* Optional audio: if module loading fails, gameplay continues silently. */
static int audio=0,beep=0,phase=0,ambient=0;
static short pcm[512] __attribute__((aligned(64)));
void audio_init(void){
 int result=-1;
 if(SifLoadModule("rom0:LIBSD",0,NULL)<0)return;
 if(SifExecModuleBuffer(audsrv_irx,sizeof(audsrv_irx),0,NULL,&result)<0 || result<0)return;
 if(audsrv_init()!=0)return;
 struct audsrv_fmt_t fmt;fmt.freq=22050;fmt.bits=16;fmt.channels=1;
 if(audsrv_set_format(&fmt)!=0)return;
 audsrv_set_volume(35);audio=1;
}
void audio_tick(void){
 if(!audio || audsrv_available()<(int)sizeof(pcm))return;
 for(int i=0;i<512;i++){
  int sample=0;
  if(beep>0){
   phase=(phase+1)%32;
   sample=(phase<16?1:-1)*(beep*12);
   beep--;
  }
  if(!menu && !paused){
   ambient=(ambient+1)%200;int wave=ambient<100?ambient:200-ambient;
   sample+=(wave-50)*12;
  }
  pcm[i]=sample;
 }
 audsrv_play_audio((const char *)pcm,sizeof(pcm));
}

void audio_beep(void){ if(audio) beep=1800; }

