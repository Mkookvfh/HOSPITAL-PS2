#include <tamtypes.h>
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <libpad.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <libmc.h>
#include "game.h"
#include "sim.h"
#include "render.h"
#include "input.h"
#include "audio.h"
int main(void){
 dmaKit_init(D_CTRL_RELE_OFF,D_CTRL_MFD_OFF,D_CTRL_STS_UNSPEC,D_CTRL_STD_OFF,D_CTRL_RCYC_8,0);
 dmaKit_chan_init(DMA_CHANNEL_GIF);
 GSGLOBAL *g=gsKit_init_global();g->Mode=GS_MODE_NTSC;g->Width=640;g->Height=448;
 gsKit_init_screen(g);gsKit_mode_switch(g,GS_ONESHOT);
 gsKit_clear(g,GS_SETREG_RGBAQ(30,100,170,0x80,0));gsKit_queue_exec(g);gsKit_sync_flip(g);
 SifInitRpc(0);SifLoadModule("rom0:SIO2MAN",0,NULL);SifLoadModule("rom0:PADMAN",0,NULL);
 SifLoadModule("rom0:MCMAN",0,NULL);SifLoadModule("rom0:MCSERV",0,NULL);
 mcok=mcInit(MC_TYPE_MC)>=0;staff=doctors+nurses;
 audio_init();padInit(0);int ok=padPortOpen(0,0,padbuf);int analogReady=0;
 while(1){
  struct padButtonStatus p;int state=ok?padGetState(0,0):0;
  if(state==PAD_STATE_DISCONN)analogReady=0;
  if(state==PAD_STATE_STABLE && !analogReady){
   if(padInfoMode(0,0,PAD_MODECURID,0)==PAD_TYPE_DUALSHOCK)padSetMainMode(0,0,PAD_MMODE_DUALSHOCK,PAD_MMODE_LOCK);
   analogReady=1;
  }
  if((state==PAD_STATE_STABLE || state==PAD_STATE_FINDCTP1) && padRead(0,0,&p))input_handle(0xffff ^ p.btns);
  if(!menu)sim_update();
  audio_tick();if(noticeTime>0)noticeTime--;
  render_frame(g);
 }
 return 0;
}
