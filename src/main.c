/* HOSPITAL PS2: platform setup and the frame loop. */
#include <tamtypes.h>
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <libpad.h>
#include <gsKit.h>
#include <dmaKit.h>
#include "gfx.h"
#include "game.h"
#include "save.h"
#include "audio.h"
#include "render3d.h"
#include "fx.h"
#include "ui.h"
#include "frame_diag.h"
#include "profiler.h"
#include "mempool.h"
#include <stdio.h>

static char padbuf[256] __attribute__((aligned(64)));
static int draw_budget_warned;

/* Read the active gsKit oneshot queue before submitting the frame.
   This is a runtime diagnostic: it does not alter the draw queue. */
static int gs_queue_percent(GSGLOBAL *g){
 if(!g||!g->Os_Queue||g->Os_AllocSize<=0)return -1;
 GSQUEUE *q=g->Os_Queue;
 if(q->dbuf<0||q->dbuf>1||!q->pool[q->dbuf]||!q->pool_cur)return -1;
 unsigned int used=(unsigned int)((unsigned char*)q->pool_cur-(unsigned char*)q->pool[q->dbuf]);
 if(used>(unsigned int)g->Os_AllocSize)return 100;
 return (int)(used*100u/(unsigned int)g->Os_AllocSize);
}

static GSGLOBAL *video_init(void){
 dmaKit_init(D_CTRL_RELE_OFF,D_CTRL_MFD_OFF,D_CTRL_STS_UNSPEC,D_CTRL_STD_OFF,D_CTRL_RCYC_8,0);
 dmaKit_chan_init(DMA_CHANNEL_GIF);
 /* 3D needs more than the default 1 MB queue: furnished rooms covering the
    whole map need several MB. */
 GSGLOBAL *g=gsKit_init_global_custom(6*1024*1024,GS_RENDER_QUEUE_PER_POOLSIZE);
 g->Mode=GS_MODE_NTSC;g->Width=640;g->Height=448;
 gsKit_init_screen(g);gsKit_mode_switch(g,GS_ONESHOT);
 gsKit_clear(g,col(30,100,170));gsKit_queue_exec(g);gsKit_sync_flip(g);
 return g;
}
int main(void){
 GSGLOBAL *g=video_init();
 SifInitRpc(0);
 SifLoadModule("rom0:SIO2MAN",0,NULL);SifLoadModule("rom0:PADMAN",0,NULL);
 SifLoadModule("rom0:MCMAN",0,NULL);SifLoadModule("rom0:MCSERV",0,NULL);
 mempool_init();
 game_init();
 save_init();
 audio_init();
 padInit(0);
 frame_diag_init();
 int pad=padPortOpen(0,0,padbuf);
 while(1){
  profiler_draw_calls_reset();
  frame_diag_begin_frame();
  frame_diag_stage_begin(FRAME_DIAG_INPUT);
  struct padButtonStatus status;
  if(pad && padGetState(0,0)==PAD_STATE_STABLE && padRead(0,0,&status)){
   u32 buttons=0xffff ^ status.btns;
   /* L3 follows a person in play; it toggles the profiler in the menu. */
   if(ui_menu_open())frame_diag_input(buttons);
   ui_input(buttons);
  }
  frame_diag_stage_end(FRAME_DIAG_INPUT);
  frame_diag_stage_begin(FRAME_DIAG_SIMULATION);
  if(!ui_menu_open()){
   game_step();
   if(!game.paused)fx_update();
  }
  patient_visual_update();
  frame_diag_stage_begin(FRAME_DIAG_AUDIO);
  audio_tick();
  frame_diag_stage_end(FRAME_DIAG_AUDIO);
  camera_update();
  frame_diag_stage_end(FRAME_DIAG_SIMULATION);

  frame_diag_stage_begin(FRAME_DIAG_WORLD);
  gsKit_clear(g,col(26,42,54));
  world_draw(g);
  frame_diag_stage_end(FRAME_DIAG_WORLD);

  frame_diag_stage_begin(FRAME_DIAG_EFFECTS);
  fx_draw(g);
  frame_diag_stage_end(FRAME_DIAG_EFFECTS);

  frame_diag_stage_begin(FRAME_DIAG_UI);
  ui_draw(g);
  /* Current and peak queue occupancy help identify GS drawbuffer exhaustion.
     The read happens after all scene/UI commands and before queue execution. */
  static int gs_queue_peak=0;
  int gs_queue_now=gs_queue_percent(g);
  if(gs_queue_now>=0){
   if(gs_queue_now>gs_queue_peak)gs_queue_peak=gs_queue_now;
   u64 qc=gs_queue_now>=90?col(255,85,75):gs_queue_now>=70?col(255,205,80):col(120,220,190);
   label(g,8,68,"GS",1,Z_HUD,qc);number(g,25,68,gs_queue_now,1,qc);label(g,39,68,"%",1,Z_HUD,qc);
   label(g,53,68,"MAX",1,Z_HUD,col(190,205,215));number(g,83,68,gs_queue_peak,1,col(190,205,215));
   label(g,97,68,"%",1,Z_HUD,col(190,205,215));
  }
  /* The profiler overlay is emitted after ui_draw so it remains on top. */
  frame_diag_draw(g);
  frame_diag_stage_end(FRAME_DIAG_UI);
  if(profiler_draw_calls()>100&&!draw_budget_warned){printf("[PERF] GS draw calls/frame: %u (budget 100)\n",profiler_draw_calls());draw_budget_warned=1;}
  if(profiler_draw_calls()<=100)draw_budget_warned=0;

  frame_diag_stage_begin(FRAME_DIAG_GS_QUEUE);
  gsKit_queue_exec(g);
  /* Let this frame reach the GS completely before gsKit_sync_flip starts its
     own GIF DMA; starting it early cuts the frame off and FINISH never comes. */
  dmaKit_wait(DMA_CHANNEL_GIF,0);
  gsKit_finish();
  frame_diag_stage_end(FRAME_DIAG_GS_QUEUE);

  frame_diag_stage_begin(FRAME_DIAG_VSYNC);
  gsKit_sync_flip(g);
  gsKit_TexManager_nextFrame(g);
  frame_diag_stage_end(FRAME_DIAG_VSYNC);
  frame_diag_end_frame();
 }
 return 0;
}
