#include <tamtypes.h>
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <libpad.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <math.h>

static char padbuf[256] __attribute__((aligned(64)));
static int px=5, py=5, mode=0, count=0, money=1000;
static unsigned char tiles[12][16];
static u32 prev;
static int padok;
static u64 col(int r,int g,int b){return GS_SETREG_RGBAQ(r,g,b,0x80,0);}
static void rect(GSGLOBAL *gs,float x,float y,float w,float h,u64 c){
 gsKit_prim_sprite(gs,x,y,x+w,y+h,1,c);
}
static void diamond(GSGLOBAL *gs,int x,int y,u64 c){
 float sx=320+(x-y)*16, sy=70+(x+y)*9;
 gsKit_prim_triangle(gs,sx,sy,sx+15,sy+9,sx,sy+18,1,c);
 gsKit_prim_triangle(gs,sx,sy,sx,sy+18,sx-15,sy+9,1,c);
}
int main(void){
 dmaKit_init(D_CTRL_RELE_OFF,D_CTRL_MFD_OFF,D_CTRL_STS_UNSPEC,D_CTRL_STD_OFF,D_CTRL_RCYC_8,0);
 dmaKit_chan_init(DMA_CHANNEL_GIF);
 GSGLOBAL *gs=gsKit_init_global();
 gs->Mode=GS_MODE_NTSC; gs->Width=640; gs->Height=448;
 gsKit_init_screen(gs); gsKit_mode_switch(gs,GS_ONESHOT);
 // Show a visible boot frame before initializing I/O.
 gsKit_clear(gs,col(30,100,170));
 gsKit_queue_exec(gs); gsKit_sync_flip(gs);
 SifInitRpc(0);
 SifLoadModule("rom0:SIO2MAN",0,NULL);
 SifLoadModule("rom0:PADMAN",0,NULL);
 padInit(0);
 padok=padPortOpen(0,0,padbuf);
 while(1){
  struct padButtonStatus p;
  if(padok && padGetState(0,0)==PAD_STATE_STABLE && padRead(0,0,&p)){
   u32 b=0xffff ^ p.btns, hit=b & ~prev; prev=b;
   if(hit & PAD_UP) {if(py>0)py--;}
   if(hit & PAD_DOWN) {if(py<11)py++;}
   if(hit & PAD_LEFT) {if(px>0)px--;}
   if(hit & PAD_RIGHT) {if(px<15)px++;}
   if(hit & PAD_L1) mode=(mode+2)%3;
   if(hit & PAD_R1) mode=(mode+1)%3;
   if((hit & PAD_CROSS) && !tiles[py][px] && money>=50){tiles[py][px]=mode+1;money-=50;count++;}
   if((hit & PAD_CIRCLE) && tiles[py][px]){tiles[py][px]=0;money+=50;count--;}
  }
  gsKit_clear(gs,col(26,42,54));
  for(int y=0;y<12;y++)for(int x=0;x<16;x++){
   int t=tiles[y][x];
   diamond(gs,x,y,t==1?col(80,190,160):t==2?col(100,150,220):t==3?col(230,180,90):col(180,205,195));
   if(x==px && y==py){
    float sx=320+(x-y)*16,sy=70+(x+y)*9;
    gsKit_prim_triangle(gs,sx,sy+4,sx+9,sy+9,sx,sy+14,1,col(255,245,100));
    gsKit_prim_triangle(gs,sx,sy+4,sx,sy+14,sx-9,sy+9,1,col(255,245,100));
   }
  }
  rect(gs,0,0,640,40,col(35,55,70));
  rect(gs,12,10,money/4,12,col(70,200,130));
  rect(gs,0,410,640,38,col(35,55,70));
  rect(gs,20+mode*55,419,40,18,mode==0?col(80,190,160):mode==1?col(100,150,220):col(230,180,90));
  gsKit_queue_exec(gs); gsKit_sync_flip(gs); gsKit_TexManager_nextFrame(gs);
 }
 return 0;
}
