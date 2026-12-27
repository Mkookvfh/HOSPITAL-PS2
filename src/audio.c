#include <tamtypes.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <audsrv.h>
#include <iopheap.h>
#include <sbv_patches.h>
#include "audio.h"
#include "game.h"
#include "audsrv_irx.h"

#define RATE 22050
#define BLOCK 512
#define STEP (RATE*60/112/2) /* eighth notes at 112 BPM */
#define VOICES 2

static int ready=0,music=1;
static short pcm[BLOCK] __attribute__((aligned(64)));

/* Frequencies in Hz; 0 is a rest. An original 32-step loop. */
static const short melody[32]={
 523,0,659,784, 880,784,659,0,  587,0,698,880, 784,0,587,0,
 523,659,784,1047, 988,0,784,0, 880,784,698,587, 659,0,523,0};
static const short bass[32]={
 131,0,196,0, 175,0,196,0, 147,0,220,0, 196,0,147,0,
 131,0,196,0, 165,0,247,0, 175,0,220,0, 196,0,131,0};

/* An effect is up to four notes of equal length. Frequency 1 means noise. */
typedef struct { short note[4]; short count,len,volume; } Effect;
static const Effect effects[SFX_COUNT]={
 {{1320,0,0,0},1,400,1800},        /* move */
 {{1,196,262,0},3,900,4500},       /* build: thud then two tones */
 {{392,294,0,0},2,1400,3500},      /* sell */
 {{988,1319,1319,0},3,1500,3500},  /* cash */
 {{147,0,139,0},3,1600,4500},      /* error */
 {{523,659,784,1047},4,1800,4000}, /* upgrade */
 {{880,0,0,0},1,650,1800},        /* patient arrival */
 {{659,784,988,0},3,900,2600},    /* treatment completed */
 {{880,1047,1319,0},3,1000,3000},/* save/load */
 {{523,659,784,0},3,900,2600},   /* hire */
 {{392,330,262,0},3,950,2200},   /* patient leaves */
 {{440,660,880,0},3,850,2400},   /* repair */
 {{110,0,82,0},2,1800,3600},     /* power outage */
 {{392,523,659,0},3,900,2600},   /* power restored */
 {{784,988,1175,1319},4,1300,3200}, /* VIP arrival */
 {{180,110,75,0},3,1200,3600},   /* equipment failure */
 {{659,784,988,0},3,900,2400},   /* reputation increase */
 {{659,880,1047,1319},4,1600,3200}, /* diagnosis complete: bright handoff */
 {{330,220,330,0},3,1500,3000}, /* forced treatment warning */\n {{784,659,523,0},3,1200,2100}, /* ghost presence */
};
typedef struct { const Effect *e; int pos; u32 phase; } Voice;
static Voice voice[VOICES];
static int next_voice=0,song_pos=0;
static u32 lead_phase=0,bass_phase=0,noise=0x1234567,hum_phase=0;

static u32 increment(int hz){return (u32)hz*(0xffffffffu/RATE);}
static int square(u32 phase){return phase<0x80000000u?1:-1;}
static int triangle(u32 phase){ /* -1024..1023 */
 int v=phase>>21;
 return v<1024?v-512:1535-v;
}
void audio_play(Sfx s){
 if((int)s<0||s>=SFX_COUNT)return;
 /* Navigation ticks must not cut off treatment, errors or alerts. */
 if(s==SFX_MOVE){
  int free_slot=-1;
  for(int i=0;i<VOICES;i++)if(!voice[i].e){free_slot=i;break;}
  if(free_slot<0)return;
  next_voice=free_slot;
 }else{
  for(int i=0;i<VOICES;i++)if(!voice[i].e){next_voice=i;break;}
 }
 voice[next_voice].e=&effects[s];
 voice[next_voice].pos=0;voice[next_voice].phase=0;
 next_voice=(next_voice+1)%VOICES;
}
void audio_set_music(int on){music=on;}
int audio_music(void){return music;}

static int music_sample(void){
 int step=(song_pos/STEP)%32,t=song_pos%STEP;
 if(++song_pos>=STEP*32)song_pos=0;
 /* short attack, linear decay: avoids clicks between notes */
 int env=t<100?t*STEP/100:STEP-t;
 int s=0;
 if(melody[step]){
  lead_phase+=increment(melody[step]);
  s+=square(lead_phase)*(1100*env/STEP);
 }
 if(bass[step]){
  bass_phase+=increment(bass[step]);
  s+=triangle(bass_phase)*3*env/STEP;
 }
 return s;
}
static int voice_sample(Voice *v){
 if(!v->e)return 0;
 int n=v->pos/v->e->len,t=v->pos%v->e->len;
 if(n>=v->e->count){v->e=0;return 0;}
 v->pos++;
 int hz=v->e->note[n];
 if(!hz)return 0;
 int amp=v->e->volume*(v->e->len-t)/v->e->len;
 if(hz==1){noise^=noise<<13;noise^=noise>>17;noise^=noise<<5;return (noise&1)?amp:-amp;}
 v->phase+=increment(hz);
 return square(v->phase)*amp;
}
void audio_mix(short *out,int n){
 int patients=game_active_patients();if(patients>8)patients=8;
 u32 hum_inc=increment(48u+(unsigned int)patients*2u);
 for(int i=0;i<n;i++){
  int s=music?music_sample():0;
  hum_phase+=hum_inc;
  s+=square(hum_phase)*45;
  for(int k=0;k<VOICES;k++)s+=voice_sample(&voice[k]);
  if(s>32767)s=32767;
  if(s<-32768)s=-32768;
  out[i]=s;
 }
}
void audio_init(void){
 int result=-1;
 if(SifLoadModule("rom0:LIBSD",0,NULL)<0)return;
 /* the ROM loader refuses modules from EE memory until patched */
 SifInitIopHeap();
 if(sbv_patch_enable_lmb()!=0)return;
 if(SifExecModuleBuffer(audsrv_irx,sizeof(audsrv_irx),0,NULL,&result)<0 || result<0)return;
 if(audsrv_init()!=0)return;
 struct audsrv_fmt_t fmt;
 fmt.freq=RATE;fmt.bits=16;fmt.channels=1;
 if(audsrv_set_format(&fmt)!=0)return;
 audsrv_set_volume(60);ready=1;
}
void audio_tick(void){
 if(!ready || audsrv_available()<(int)sizeof(pcm))return;
 audio_mix(pcm,BLOCK);
 audsrv_play_audio((const char *)pcm,sizeof(pcm));
}
