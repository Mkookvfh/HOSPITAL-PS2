#include <tamtypes.h>
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <libpad.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <stdlib.h>

#define W 16
#define H 12
#define MAX_PAT 12
static char padbuf[256] __attribute__((aligned(64)));
static unsigned char tile[H][W];
static int px=5,py=5,mode=0,money=1500,staff=1,treated=0,paused=0,fast=0,frame=0,tick=0,spawn=0;
static u32 prev=0;
static int cost[4]={100,250,350,25};
typedef struct { int active,x,y,stage,wait,tx,ty; } Patient;
static Patient pat[MAX_PAT];
static u64 col(int r,int g,int b){return GS_SETREG_RGBAQ(r,g,b,0x80,0);}
static void rect(GSGLOBAL *g,float x,float y,float w,float h,u64 c){gsKit_prim_sprite(g,x,y,x+w,y+h,1,c);}
static void tri(GSGLOBAL *g,float a,float b,float c,float d,float e,float f,u64 k){gsKit_prim_triangle(g,a,b,c,d,e,f,1,k);}
static void quad(GSGLOBAL *g,float x,float y,float w,float h,u64 c){
 tri(g,x,y,x+w,y+h,x,y+2*h,c);tri(g,x,y,x,y+2*h,x-w,y+h,c);
}
static float sx(int x,int y){return 320+(x-y)*16;}
static float sy(int x,int y){return 65+(x+y)*9;}
static u64 roomcol(int t){return t==1?col(65,190,170):t==2?col(80,150,235):t==3?col(235,170,70):col(125,145,155);}
static void room(GSGLOBAL *g,int x,int y,int t){
 float a=sx(x,y),b=sy(x,y);
 if(t==4){quad(g,a,b+1,15,8,roomcol(t));return;}
 int h=t==1?12:t==2?20:15;
 u64 side= t==1?col(35,115,105):t==2?col(48,90,155):col(155,100,42);
 u64 front=t==1?col(50,150,135):t==2?col(65,115,185):col(195,130,50);
 tri(g,a-13,b+9,a,b+18,a,b+18-h,side);
 tri(g,a-13,b+9,a,b+18-h,a-13,b+9-h,side);
 tri(g,a,b+18,a+13,b+9,a+13,b+9-h,front);
 tri(g,a,b+18,a+13,b+9-h,a,b+18-h,front);
 quad(g,a,b-h,13,8,roomcol(t));
 rect(g,a-3,b-h+5,6,3,col(235,245,245));
}
/* Compact 3x5 pixel font, 0-9 then A-Z. */
static const unsigned short font[]={
 0x7b6f,0x2492,0x73e7,0x73cf,0x5bc9,0x79cf,0x79ef,0x7249,0x7bef,0x7bcf,
 0x2bed,0x6bae,0x7927,0x6b6e,0x79e7,0x79e4,0x796f,0x5bed,0x7497,0x124e,
 0x5bad,0x4927,0x5fed,0x5f6d,0x7b6f,0x7be4,0x7b7b,0x7bad,0x79cf,0x7492,
 0x5b6f,0x5b6a,0x5bfd,0x5aad,0x5a92,0x72a7};
static void label(GSGLOBAL *g,int x,int y,const char *s,int scale,u64 c){
 for(;*s;s++,x+=4*scale){
  int n=*s>='0'&&*s<='9'?*s-'0':*s>='A'&&*s<='Z'?*s-'A'+10:-1;
  if(n<0)continue;
  unsigned short bits=font[n];
  for(int r=0;r<5;r++)for(int k=0;k<3;k++)
   if(bits & (1<<(14-r*3-k)))rect(g,x+k*scale,y+r*scale,scale,scale,c);
 }
}
static void number(GSGLOBAL *g,int x,int y,int n,int scale,u64 c){
 char s[12];int i=0; if(n<0)n=0;
 do{s[i++]='0'+n%10;n/=10;}while(n && i<10);
 for(int j=0;j<i/2;j++){char t=s[j];s[j]=s[i-1-j];s[i-1-j]=t;}s[i]=0;label(g,x,y,s,scale,c);
}
static int findroom(int type,int x,int y,int *ox,int *oy){
 int best=999;
 for(int j=0;j<H;j++)for(int i=0;i<W;i++)if(tile[j][i]==type){
  int d=abs(i-x)+abs(j-y);if(d<best){best=d;*ox=i;*oy=j;}
 }return best!=999;
}
static int roomcount(int type){int n=0;for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(tile[y][x]==type)n++;return n;}
/* Breadth-first path: other rooms are obstacles; destination may be a room. */
static int step(Patient *p){
 int q[W*H],parent[W*H],head=0,tail=0,start=p->y*W+p->x,goal=p->ty*W+p->tx;
 if(start==goal)return 1;
 for(int i=0;i<W*H;i++)parent[i]=-1;
 parent[start]=start;q[tail++]=start;
 const int dx[4]={1,-1,0,0},dy[4]={0,0,1,-1};
 while(head<tail && parent[goal]<0){
  int v=q[head++],x=v%W,y=v/W;
  for(int k=0;k<4;k++){
   int nx=x+dx[k],ny=y+dy[k];if(nx<0||nx>=W||ny<0||ny>=H)continue;
   int n=ny*W+nx;if(parent[n]>=0)continue;
   if(n!=goal && tile[ny][nx] && tile[ny][nx]!=4)continue;
   parent[n]=v;q[tail++]=n;
  }
 }
 if(parent[goal]<0)return 0;
 int n=goal;while(parent[n]!=start)n=parent[n];
 p->x=n%W;p->y=n/W;return n==goal;
}
static void sim(void){
 if(!paused && ++frame%(fast?6:12)==0){
  tick++;
  if(++spawn>=8){
   spawn=0;
   int rx,ry;
   if(findroom(1,0,0,&rx,&ry))for(int i=0;i<MAX_PAT;i++)if(!pat[i].active){
    Patient *p=&pat[i];p->active=1;p->x=0;p->y=H-1;p->stage=0;p->wait=0;p->tx=rx;p->ty=ry;break;
   }
  }
  for(int i=0;i<MAX_PAT;i++){
   Patient *p=&pat[i];if(!p->active)continue;
   if(p->stage==3){p->active=0;continue;}
   if(p->x!=p->tx || p->y!=p->ty){step(p);continue;}
   int needed=p->stage+1;
   if(tile[p->y][p->x]!=needed){p->wait=0;if(!findroom(needed,p->x,p->y,&p->tx,&p->ty))continue;}
   if(p->stage==0){
    if(findroom(2,p->x,p->y,&p->tx,&p->ty)){p->stage=1;p->wait=0;}
   }else if(p->stage==1){
    if(staff>0 && ++p->wait>=4 && findroom(3,p->x,p->y,&p->tx,&p->ty)){p->stage=2;p->wait=0;}
   }else if(staff>0 && ++p->wait>=5){
    money+=150;treated++;p->stage=3;
   }
  }
 }
}
static void input(u32 b){
 u32 hit=b & ~prev;prev=b;
 if(hit & PAD_UP){if(py>0)py--;}
 if(hit & PAD_DOWN){if(py<H-1)py++;}
 if(hit & PAD_LEFT){if(px>0)px--;}
 if(hit & PAD_RIGHT){if(px<W-1)px++;}
 if(hit & PAD_L1)mode=(mode+3)%4;
 if(hit & PAD_R1)mode=(mode+1)%4;
 if(hit & PAD_CROSS){
  if(!tile[py][px] && money>=cost[mode]){tile[py][px]=mode+1;money-=cost[mode];}
 }
 if(hit & PAD_CIRCLE){
  int t=tile[py][px],busy=0;
  for(int i=0;i<MAX_PAT;i++)if(pat[i].active && ((pat[i].x==px && pat[i].y==py)||(pat[i].tx==px && pat[i].ty==py)))busy=1;
  if(t && !busy){tile[py][px]=0;money+=cost[t-1]/2;}
 }
 if(hit & PAD_TRIANGLE){if(money>=200 && staff<8){money-=200;staff++;}}
 if(hit & PAD_START)paused=!paused;
 if(hit & PAD_SELECT)fast=!fast;
}
int main(void){
 dmaKit_init(D_CTRL_RELE_OFF,D_CTRL_MFD_OFF,D_CTRL_STS_UNSPEC,D_CTRL_STD_OFF,D_CTRL_RCYC_8,0);
 dmaKit_chan_init(DMA_CHANNEL_GIF);
 GSGLOBAL *g=gsKit_init_global();g->Mode=GS_MODE_NTSC;g->Width=640;g->Height=448;
 gsKit_init_screen(g);gsKit_mode_switch(g,GS_ONESHOT);
 gsKit_clear(g,col(30,100,170));gsKit_queue_exec(g);gsKit_sync_flip(g);
 SifInitRpc(0);SifLoadModule("rom0:SIO2MAN",0,NULL);SifLoadModule("rom0:PADMAN",0,NULL);
 padInit(0);int ok=padPortOpen(0,0,padbuf);
 while(1){
  struct padButtonStatus p;
  if(ok && padGetState(0,0)==PAD_STATE_STABLE && padRead(0,0,&p))input(0xffff ^ p.btns);
  sim();
  gsKit_clear(g,col(26,42,54));
  for(int d=0;d<W+H-1;d++)for(int y=0;y<H;y++){
   int x=d-y;if(x<0||x>=W)continue;
   float a=sx(x,y),b=sy(x,y);
   quad(g,a,b,15,8,col(180,205,195));
   if(tile[y][x])room(g,x,y,tile[y][x]);
   if(x==px && y==py){
    quad(g,a,b+4,10,5,col(255,235,80));
   }
   for(int i=0;i<MAX_PAT;i++)if(pat[i].active && pat[i].x==x && pat[i].y==y){
    float off=(i%3-1)*4;
    rect(g,a+off-3,b-6,6,10,col(245,245,230));
    rect(g,a+off-3,b-11,6,5,col(235,175,125));
   }
  }
  u64 white=col(235,245,245);
  rect(g,0,0,640,42,col(35,55,70));
  label(g,12,8,"CASH",2,white);number(g,55,8,money,2,col(80,220,145));
  label(g,175,8,"STAFF",2,white);number(g,225,8,staff,2,white);
  label(g,300,8,"CURED",2,white);number(g,350,8,treated,2,white);
  label(g,425,8,paused?"PAUSE":fast?"FAST":"PLAY",2,white);
  rect(g,0,410,640,38,col(35,55,70));
  const char *names[4]={"RECEPTION","CLINIC","WARD","FLOOR"};
  for(int i=0;i<4;i++){
   int x=8+i*112;rect(g,x,416,104,25,i==mode?roomcol(i+1):col(55,75,85));
   label(g,x+5,422,names[i],2,white);
  }
  number(g,465,422,cost[mode],2,white);
  gsKit_queue_exec(g);gsKit_sync_flip(g);gsKit_TexManager_nextFrame(g);
 }
 return 0;
}
