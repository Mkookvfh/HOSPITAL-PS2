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

static char padbuf[256] __attribute__((aligned(64)));

static GSGLOBAL *video_init(void){
 dmaKit_init(D_CTRL_RELE_OFF,D_CTRL_MFD_OFF,D_CTRL_STS_UNSPEC,D_CTRL_STD_OFF,D_CTRL_RCYC_8,0);
 dmaKit_chan_init(DMA_CHANNEL_GIF);
 /* 3D needs more than the default 1 MB queue: a full map is about 2 MB. */
 GSGLOBAL *g=gsKit_init_global_custom(4*1024*1024,GS_RENDER_QUEUE_PER_POOLSIZE);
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
 game_init();
 save_init();
 audio_init();
 padInit(0);
 int pad=padPortOpen(0,0,padbuf);
 while(1){
  struct padButtonStatus status;
  if(pad && padGetState(0,0)==PAD_STATE_STABLE && padRead(0,0,&status))ui_input(0xffff ^ status.btns);
  if(!ui_menu_open()){
   game_step();
   if(!game.paused)fx_update();
  }
  patient_visual_update();
  audio_tick();
  camera_update();
  gsKit_clear(g,col(26,42,54));
  world_draw(g);
  fx_draw(g);
  ui_draw(g);
  gsKit_queue_exec(g);gsKit_sync_flip(g);gsKit_TexManager_nextFrame(g);
 }
 return 0;
}
