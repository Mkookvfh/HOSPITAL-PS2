#include "frame_diag.h"
#if FRAME_DIAG_ENABLED
#include <timer.h>
#include <libpad.h>
#include <stdio.h>
#include "gfx.h"
#include "profiler.h"
#define BW 72
static const char*names[8]={"INPUT","PATH","AI","PHYS","3D","2D","AUDIO","IDLE"};
static u32 starts[8],fs,hist[60],sum,cursor,count,prev;
static int overlay=1,active_frame,active[8];static unsigned char warned[8];
static u32 ticks_us(u32 t){return(u32)(((u64)t*14563556u)>>32);}
static void reset_data(void){unsigned int i;profiler_reset();sum=cursor=count=0;for(i=0;i<60;i++)hist[i]=0;for(i=0;i<8;i++){starts[i]=0;active[i]=0;warned[i]=0;}}
void frame_diag_init(void){reset_data();prev=0;overlay=1;active_frame=0;}
void frame_diag_input(u32 b){u32 p=b&~prev;prev=b;if(p&PAD_L3){overlay=!overlay;if(overlay)reset_data();}}
void frame_diag_begin_frame(void){unsigned int i;active_frame=overlay;for(i=0;i<8;i++)active[i]=0;if(active_frame)fs=cpu_ticks();}
void frame_diag_stage_begin(FrameDiagStage s){if(overlay&&active_frame&&(unsigned int)s<8){starts[s]=cpu_ticks();active[s]=1;}}
void frame_diag_stage_end(FrameDiagStage s){u32 v;if(!overlay||!active_frame||(unsigned int)s>=8||!active[s])return;v=ticks_us(cpu_ticks()-starts[s]);active[s]=0;profiler_sample((ProfilerSlot)s,v);if(v>PROFILER_WARN_US&&!warned[s]){printf("[PERF] %s exceeded 12ms: %u us\n",names[s],v);warned[s]=1;}else if(v<=PROFILER_WARN_US)warned[s]=0;}
void frame_diag_draw(GSGLOBAL*g){u32 total=count?sum/count:0,fps=total?1000000u/total:0;const u64 w=col(235,245,245),m=col(165,190,205),gr=col(100,220,170),go=col(255,205,80),rd=col(255,105,90);int i;if(!overlay||!g)return;rect(g,398,66,238,112,col(17,30,43));rect(g,398,66,238,14,col(37,76,88));label(g,404,68,"PERF",1,Z_HUD,w);number(g,444,68,(int)(total/1000),1,go);label(g,466,68,"ms",1,Z_HUD,m);label(g,494,68,"FPS",1,Z_HUD,w);number(g,528,68,(int)fps,1,Z_HUD,gr);for(i=0;i<8;i++){u32 v=profiler_average_us((ProfilerSlot)i);int y=84+i*11,b=total?(int)(v*BW/total):0;u64 cc=v>PROFILER_WARN_US?rd:(v>8000?go:gr);if(b>BW)b=BW;label(g,404,y,names[i],1,Z_HUD,w);number(g,454,y,(int)v,1,Z_HUD,m);rect(g,510,y+4,BW,3,col(47,65,76));if(b>0)rect(g,510,y+4,b,3,cc);}}
void frame_diag_end_frame(void){if(!active_frame)return;if(overlay){u32 v=ticks_us(cpu_ticks()-fs);if(count==60)sum-=hist[cursor];else count++;hist[cursor]=v;sum+=v;cursor=(cursor+1)%60;}active_frame=0;}
#endif
