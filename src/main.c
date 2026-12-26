#include <tamtypes.h>
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <libpad.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <stdlib.h>
#include <libmc.h>
#include <fcntl.h>
#include <string.h>
#include <audsrv.h>
#include "audsrv_irx.h"

#define W 16
#define H 12
#define MAX_PAT 12
static char padbuf[256] __attribute__((aligned(64)));
static unsigned char tile[H][W];
static unsigned char furn[H][W];
static int px=5,py=5,mode=0,money=1500,staff=1,treated=0,paused=0,fast=0,frame=0,tick=0,spawn=0;
static int heldFurniture=0,heldX=-1,heldY=-1;
static u32 prev=0;
static int viewRot=0,zoomLevel=1,worldDraw=0;
static const float zoomScale[6]={0.75f,1.0f,1.5f,2.0f,3.0f,4.0f};
static float cameraX=320.0f,cameraY=215.0f,cameraZoom=1.0f;
static int doctors=1,nurses=1,menu=0,choice=0,notice=0,noticeTime=0,mcok=0;
static int cost[7]={100,250,350,25,60,100,120};
typedef struct { int active,x,y,stage,wait,tx,ty; } Patient;
static Patient pat[MAX_PAT];
static u64 col(int r,int g,int b){return GS_SETREG_RGBAQ(r,g,b,0x80,0);}
static float vx(float x){return worldDraw?320+(x-cameraX)*cameraZoom:x;}
static float vy(float y){return worldDraw?215+(y-cameraY)*cameraZoom:y;}
static void rect(GSGLOBAL *g,float x,float y,float w,float h,u64 c){gsKit_prim_sprite(g,vx(x),vy(y),vx(x+w),vy(y+h),1,c);}
static void tri(GSGLOBAL *g,float a,float b,float c,float d,float e,float f,u64 k){gsKit_prim_triangle(g,vx(a),vy(b),vx(c),vy(d),vx(e),vy(f),1,k);}
static void quad(GSGLOBAL *g,float x,float y,float w,float h,u64 c){
 tri(g,x,y,x+w,y+h,x,y+2*h,c);tri(g,x,y,x,y+2*h,x-w,y+h,c);
}
/* Rotate the grid around its center; projection and depth share the same coordinates. */
static void viewgrid(int x,int y,float *u,float *v){
 float dx=x-(W-1)*0.5f,dy=y-(H-1)*0.5f;
 switch(viewRot){
 case 1:*u=-dy;*v=dx;break;
 case 2:*u=-dx;*v=-dy;break;
 case 3:*u=dy;*v=-dx;break;
 default:*u=dx;*v=dy;break;
 }
}
static float sx(int x,int y){float u,v;viewgrid(x,y,&u,&v);return 352+(u-v)*16;}
static float sy(int x,int y){float u,v;viewgrid(x,y,&u,&v);return 186.5f+(u+v)*9;}
static int depth(int x,int y){
 float u,v;viewgrid(x,y,&u,&v);return (int)(u+v+30);
}
static u64 roomcol(int t){return t==1?col(65,190,170):t==2?col(80,150,235):t==3?col(235,170,70):col(125,145,155);}
/* Small original pixel-art actors and furniture, drawn with GS primitives. */
static void actor(GSGLOBAL *g,float a,float b,int role,int stride){
 u64 skin=col(222,168,122), hair=col(62,47,43);
 u64 shirt=role==1?col(240,245,240):role==2?col(75,190,180):col(220,145,75);
 int leg=stride?2:0;
 quad(g,a,b-2,7,3,col(95,115,120));
 rect(g,a-4,b-5,3,6-leg,col(47,61,76));rect(g,a+1,b-5+leg,3,5-leg,col(47,61,76));
 rect(g,a-5,b-13,10,9,shirt);
 rect(g,a+3,b-12,2,8,role==0?col(180,110,55):col(155,185,185));
 rect(g,a-7,b-12+leg,2,7-leg,shirt);rect(g,a+5,b-12,2,7,shirt);
 rect(g,a-7,b-6,2,2,skin);rect(g,a+5,b-6,2,2,skin);
 rect(g,a-4,b-21,8,8,skin);rect(g,a-4,b-22,8,3,hair);
 rect(g,a-2,b-17,1,1,hair);rect(g,a+2,b-17,1,1,hair);
 if(role==1){rect(g,a-2,b-12,1,4,col(65,145,170));rect(g,a+1,b-12,1,4,col(65,145,170));}
 if(role==2){rect(g,a-4,b-23,8,3,col(240,245,240));rect(g,a-1,b-23,2,2,col(215,80,80));}
}
/* Isometric solid furniture: projected top and two visible sides. */
static void solid(GSGLOBAL *g,float a,float b,float w,float d,float h,u64 top,u64 left,u64 right){
 float lx=a-w,ly=b-w*0.5f,rx=a+d,ry=b-d*0.5f;
 float fx=a+d-w,fy=b-(w+d)*0.5f;
 /* a,b is the back corner at floor level; positive height goes upward. */
 tri(g,lx,ly-h,fx,fy-h,fx,fy,left);
 tri(g,lx,ly-h,fx,fy,lx,ly,left);
 tri(g,fx,fy-h,rx,ry-h,rx,ry,right);
 tri(g,fx,fy-h,rx,ry,fx,fy,right);
 tri(g,a,b-h,lx,ly-h,fx,fy-h,top);
 tri(g,a,b-h,fx,fy-h,rx,ry-h,top);
}
#include "bed_model.h"
static void draw_bed_model(GSGLOBAL *g,float a,float b){
 const BedTri *mesh=bedViews[viewRot&3];
 for(int i=0;i<bedCounts[viewRot&3];i++){
  const BedTri *t=&mesh[i];
  tri(g,a+t->x[0]*0.25f,b+t->y[0]*0.25f,
        a+t->x[1]*0.25f,b+t->y[1]*0.25f,
        a+t->x[2]*0.25f,b+t->y[2]*0.25f,col(t->r,t->g,t->b));
 }
}
static void furniture(GSGLOBAL *g,float a,float b,int t){
 u64 metal=col(90,110,125), light=col(205,220,225), shade=col(125,150,165);
 if(t==1){
  solid(g,a,b+3,10,10,8,col(225,185,135),col(137,89,60),col(170,115,75));
  solid(g,a,b-5,3,3,5,col(110,155,175),col(55,80,95),metal);
 }else if(t==2){
  solid(g,a,b+3,11,8,5,light,metal,shade);
  solid(g,a-4,b-3,5,6,2,col(130,205,200),col(75,150,150),shade);
 }else if(t==3){
  draw_bed_model(g,a,b);
 }
}
static void room(GSGLOBAL *g,int x,int y,int t){
 float a=sx(x,y),b=sy(x,y);
 u64 floor=t==1?col(125,205,185):t==2?col(140,185,220):t==3?col(225,195,140):col(205,215,205);
 quad(g,a,b,15,8,floor);
 if(t==4)return;
 /* Back walls only, leaving the front of each room open. */
 int h=16;
 u64 wall=t==1?col(150,205,195):t==2?col(165,195,220):col(220,195,160);
 u64 edge=col(235,240,225),trim=roomcol(t);
 tri(g,a-15,b+8,a,b,a,b-h,wall);
 tri(g,a-15,b+8,a,b-h,a-15,b+8-h,wall);
 tri(g,a,b,a+15,b+8,a+15,b+8-h,wall);
 tri(g,a,b,a+15,b+8-h,a,b-h,wall);
 tri(g,a-15,b+8-h,a,b-h,a,b-h-2,edge);
 tri(g,a-15,b+8-h,a,b-h-2,a-15,b+8-h-2,edge);
 tri(g,a,b-h,a+15,b+8-h,a+15,b+8-h-2,edge);
 tri(g,a,b-h,a+15,b+8-h-2,a,b-h-2,edge);
 /* Small inset window on the back wall. */
 if(t==2 || t==3){
  tri(g,a+3,b-h+5,a+11,b-h+9,a+11,b-h+15,col(105,165,200));
  tri(g,a+3,b-h+5,a+11,b-h+15,a+3,b-h+11,col(105,165,200));
 }else{
  rect(g,a-3,b-h+3,6,6,edge);
  rect(g,a-1,b-h+4,2,4,trim);rect(g,a-2,b-h+5,4,2,trim);
 }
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
static int patient_uses(int x,int y){
 for(int i=0;i<MAX_PAT;i++)if(pat[i].active &&
  ((pat[i].x==x && pat[i].y==y)||(pat[i].tx==x && pat[i].ty==y)))return 1;
 return 0;
}
/* Breadth-first path: other rooms are obstacles; destination may be a room. */
/* Select the nearest reachable room, not just the nearest by distance. */
static int route(Patient *p,int type,int move){
 int q[W*H],first[W*H],head=0,tail=0;
 int start=p->y*W+p->x;
 for(int i=0;i<W*H;i++)first[i]=-1;
 first[start]=start;q[tail++]=start;
 const int dx[4]={1,-1,0,0},dy[4]={0,0,1,-1};
 while(head<tail){
  int v=q[head++],x=v%W,y=v/W;
  if(tile[y][x]==type){
   p->tx=x;p->ty=y;
   if(move && v!=start){int n=first[v];p->x=n%W;p->y=n/W;}
   return 1;
  }
  for(int k=0;k<4;k++){
   int nx=x+dx[k],ny=y+dy[k];
   if(nx<0||nx>=W||ny<0||ny>=H)continue;
   int n=ny*W+nx;
   if(first[n]>=0)continue;
   if(tile[ny][nx] && tile[ny][nx]!=4 && tile[ny][nx]!=type)continue;
   first[n]=v==start?n:first[v];q[tail++]=n;
  }
 }
 return 0;
}
static int entrance_blocked(void){
 return tile[H-1][0]!=0 && tile[H-1][0]!=4;
}
static int active_patients(void){
 int n=0;for(int i=0;i<MAX_PAT;i++)if(pat[i].active)n++;return n;
}
static int reception_reachable(void){
 Patient p={0};p.x=0;p.y=H-1;
 return !entrance_blocked() && route(&p,1,0);
}
static void sim(void){
 if(paused)return;
 if(++frame<(fast?6:12))return;
 frame=0;
 tick++;
 if(++spawn>=3){
  spawn=0;
  for(int i=0;i<MAX_PAT;i++)if(!pat[i].active){
   Patient p={0};p.x=0;p.y=H-1;
   if(!entrance_blocked() && route(&p,1,0)){p.active=1;pat[i]=p;}
   break;
  }
 }
 for(int i=0;i<MAX_PAT;i++){
  Patient *p=&pat[i];if(!p->active)continue;
  if(p->stage==3){p->active=0;continue;}
  int needed=p->stage+1;
  int ox=p->x,oy=p->y;
  if(!route(p,needed,1)){p->wait=0;continue;}
  if(p->x!=p->tx || p->y!=p->ty){p->wait=0;continue;}
  if(ox!=p->x || oy!=p->y){p->wait=0;continue;}
  /* Three conditions: routine, moderate, complex. */
  int disease=i%3;
  if(p->stage==0){p->stage=1;p->wait=0;}
  else if(p->stage==1 && doctors>0){
   int duration=(4+disease*2+doctors-1)/doctors;
   if(++p->wait>=duration){p->stage=2;p->wait=0;}
  }else if(p->stage==2 && nurses>0){
   int duration=(5+disease*3+nurses-1)/nurses;
   if(++p->wait>=duration){money+=150+disease*50;treated++;p->stage=3;p->wait=0;}
  }
 }
}

typedef struct {
 u32 magic,version,checksum;
 int money,doctors,nurses,treated,px,py,mode,spawn,fast;
 unsigned char tiles[H][W]; Patient patients[MAX_PAT];
 unsigned char furniture[H][W];
} Save;
static Save data __attribute__((aligned(64)));
static u32 checksum(const Save *v){
 const unsigned char *p=(const unsigned char *)v;u32 h=2166136261u;
 for(unsigned i=12;i<sizeof(*v);i++)h=(h^p[i])*16777619u;
 return h;
}
static int syncmc(void){int result=-1;if(mcSync(MC_WAIT,NULL,&result)<0)return -100;return result;}
static int card(void){
 if(!mcok)return 0;
 int type=0,free=0,format=0;
 if(mcGetInfo(0,0,&type,&free,&format)<0)return 0;
 int r=syncmc();
 if(r==-1){if(mcGetInfo(0,0,&type,&free,&format)<0)return 0;r=syncmc();}
 return r>=0 && type==MC_TYPE_PS2 && format==MC_FORMATTED;
}
#define DIR "/BASLUS-99999HOSPITAL"
#define FILESAVE DIR "/GAME"
static void msg(int n){notice=n;noticeTime=180;}
static void savegame(void){
 if(heldFurniture){msg(6);return;}
 if(!card()){msg(3);return;}
 if(mcMkDir(0,0,DIR)<0){msg(3);return;}syncmc();
 memset(&data,0,sizeof(data));data.magic=0x48535031;data.version=2;
 data.money=money;data.doctors=doctors;data.nurses=nurses;
 data.treated=treated;data.px=px;data.py=py;data.mode=mode;data.spawn=spawn;data.fast=fast;
 memcpy(data.furniture,furn,sizeof(furn));memcpy(data.tiles,tile,sizeof(tile));memcpy(data.patients,pat,sizeof(pat));data.checksum=checksum(&data);
 if(mcOpen(0,0,FILESAVE,O_WRONLY|O_CREAT|O_TRUNC)<0){msg(3);return;}
 int fd=syncmc();if(fd<0){msg(3);return;}
 int ok=0;if(mcWrite(fd,&data,sizeof(data))>=0)ok=syncmc()==sizeof(data);
 if(mcClose(fd)>=0){if(syncmc()<0)ok=0;}else ok=0;
 msg(ok?1:3);
}
static void loadgame(void){
 if(!card()){msg(3);return;}
 if(mcOpen(0,0,FILESAVE,O_RDONLY)<0){msg(3);return;}
 int fd=syncmc();if(fd<0){msg(3);return;}
 int ok=0;if(mcRead(fd,&data,sizeof(data))>=0)ok=syncmc()==sizeof(data);
 if(mcClose(fd)>=0)syncmc();
 if(!ok||data.magic!=0x48535031||data.version!=2||data.checksum!=checksum(&data)
 ||data.px<0||data.px>=W||data.py<0||data.py>=H||data.mode<0||data.mode>=7
 ||data.doctors<0||data.doctors>8||data.nurses<0||data.nurses>8||data.money<0||data.treated<0){msg(3);return;}
 for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(data.tiles[y][x]>4 || data.furniture[y][x]>3 || (data.furniture[y][x] && data.tiles[y][x]!=4)){msg(3);return;}
 for(int i=0;i<MAX_PAT;i++){Patient *p=&data.patients[i];if(p->active &&
 (p->x<0||p->x>=W||p->y<0||p->y>=H||p->tx<0||p->tx>=W||p->ty<0||p->ty>=H||p->stage<0||p->stage>3)){msg(3);return;}}
 money=data.money;doctors=data.doctors;nurses=data.nurses;staff=doctors+nurses;
 treated=data.treated;px=data.px;py=data.py;mode=data.mode;spawn=data.spawn;fast=!!data.fast;
 memcpy(furn,data.furniture,sizeof(furn));memcpy(tile,data.tiles,sizeof(tile));memcpy(pat,data.patients,sizeof(pat));
 heldFurniture=0;heldX=-1;heldY=-1;msg(2);
}

/* Optional audio: if module loading fails, gameplay continues silently. */
static int audio=0,beep=0,phase=0,ambient=0;
static short pcm[512] __attribute__((aligned(64)));
static void audio_init(void){
 int result=-1;
 if(SifLoadModule("rom0:LIBSD",0,NULL)<0)return;
 if(SifExecModuleBuffer(audsrv_irx,sizeof(audsrv_irx),0,NULL,&result)<0 || result<0)return;
 if(audsrv_init()!=0)return;
 struct audsrv_fmt_t fmt;fmt.freq=22050;fmt.bits=16;fmt.channels=1;
 if(audsrv_set_format(&fmt)!=0)return;
 audsrv_set_volume(35);audio=1;
}
static void audio_tick(void){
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
static void input(u32 b){
 u32 hit=b & ~prev;prev=b;
 if(hit && audio)beep=1800;
 if(hit & PAD_START){menu=!menu;choice=0;return;}
 if(menu){
  if(hit & PAD_UP)choice=(choice+4)%5;
  if(hit & PAD_DOWN)choice=(choice+1)%5;
  if(hit & PAD_CIRCLE)menu=0;
  if(hit & PAD_CROSS){
   if(choice==0)savegame();
   if(choice==1)loadgame();
   if(choice==2 && money>=200 && doctors<8){money-=200;doctors++;staff=doctors+nurses;msg(4);}
   if(choice==3 && money>=150 && nurses<8){money-=150;nurses++;staff=doctors+nurses;msg(4);}
   if(choice==4)menu=0;
  }
  return;
 }
 if(hit & PAD_UP){if(py>0)py--;}
 if(hit & PAD_DOWN){if(py<H-1)py++;}
 if(hit & PAD_LEFT){if(px>0)px--;}
 if(hit & PAD_RIGHT){if(px<W-1)px++;}
 if((hit & PAD_L2) && !(b & (PAD_L1|PAD_R1))){if(zoomLevel>0)zoomLevel--;}
 if((hit & PAD_R2) && !(b & (PAD_L1|PAD_R1))){if(zoomLevel<5)zoomLevel++;}
 if(hit & PAD_L3)viewRot=(viewRot+3)%4;
 if(hit & PAD_R3)viewRot=(viewRot+1)%4;
 if(hit & PAD_L1){if(b & PAD_R2)viewRot=(viewRot+3)%4;else mode=(mode+6)%7;}
 if(hit & PAD_R1){if(b & PAD_R2)viewRot=(viewRot+1)%4;else mode=(mode+1)%7;}
 if(hit & PAD_CROSS){
  if(heldFurniture){
   if(tile[py][px]==4 && !furn[py][px] && !patient_uses(px,py)){
    furn[py][px]=heldFurniture;heldFurniture=0;heldX=-1;heldY=-1;msg(9);
   }else msg(8);
  }else if(mode>=4){
   if(tile[py][px]==4 && !furn[py][px] && money>=cost[mode] && !patient_uses(px,py)){
    furn[py][px]=mode-3;money-=cost[mode];
   }
  }else if(mode==2 && roomcount(2)<1){msg(5);}
  else if(!tile[py][px] && money>=cost[mode]){tile[py][px]=mode+1;money-=cost[mode];}
 }
 if(hit & PAD_SQUARE){
  if(!heldFurniture){
   if(furn[py][px] && tile[py][px]==4 && !patient_uses(px,py)){
    heldFurniture=furn[py][px];heldX=px;heldY=py;furn[py][px]=0;msg(7);
   }else if(patient_uses(px,py))msg(8);
  }
 }
 if(hit & PAD_CIRCLE){
  int t=tile[py][px],busy=patient_uses(px,py);
  if(heldFurniture){
   if(heldX>=0 && heldX<W && heldY>=0 && heldY<H &&
      tile[heldY][heldX]==4 && !furn[heldY][heldX]){
    furn[heldY][heldX]=heldFurniture;heldFurniture=0;heldX=-1;heldY=-1;msg(9);
   }else msg(8);
  }else if(!busy && furn[py][px]){int f=furn[py][px];furn[py][px]=0;money+=cost[f+3]/2;}
  else if(t && !busy){tile[py][px]=0;money+=cost[t-1]/2;}
 }

 if(hit & PAD_TRIANGLE)paused=!paused;
 if(hit & PAD_SELECT)fast=!fast;
}
int main(void){
 dmaKit_init(D_CTRL_RELE_OFF,D_CTRL_MFD_OFF,D_CTRL_STS_UNSPEC,D_CTRL_STD_OFF,D_CTRL_RCYC_8,0);
 dmaKit_chan_init(DMA_CHANNEL_GIF);
 GSGLOBAL *g=gsKit_init_global();g->Mode=GS_MODE_NTSC;g->Width=640;g->Height=448;
 gsKit_init_screen(g);gsKit_mode_switch(g,GS_ONESHOT);
 gsKit_clear(g,col(30,100,170));gsKit_queue_exec(g);gsKit_sync_flip(g);
 SifInitRpc(0);SifLoadModule("rom0:SIO2MAN",0,NULL);SifLoadModule("rom0:PADMAN",0,NULL);
 SifLoadModule("rom0:MCMAN",0,NULL);SifLoadModule("rom0:MCSERV",0,NULL);
 mcok=mcInit(MC_TYPE_MC)>=0;
 staff=doctors+nurses;
 audio_init();
 padInit(0);int ok=padPortOpen(0,0,padbuf);int analogReady=0;
 while(1){
  struct padButtonStatus p;
  int state=ok?padGetState(0,0):0;
  if(state==PAD_STATE_DISCONN)analogReady=0;
  if(state==PAD_STATE_STABLE && !analogReady){
   if(padInfoMode(0,0,PAD_MODECURID,0)==PAD_TYPE_DUALSHOCK)
    padSetMainMode(0,0,PAD_MMODE_DUALSHOCK,PAD_MMODE_LOCK);
   analogReady=1;
  }
  if((state==PAD_STATE_STABLE || state==PAD_STATE_FINDCTP1) && padRead(0,0,&p))input(0xffff ^ p.btns);
  if(!menu)sim();
 audio_tick();
  if(noticeTime>0)noticeTime--;
  gsKit_clear(g,col(26,42,54));
  float targetX=320.0f,targetY=215.0f;
  if(zoomLevel>=2){targetX=sx(px,py);targetY=sy(px,py)+8;}
  cameraX+=(targetX-cameraX)*0.18f;cameraY+=(targetY-cameraY)*0.18f;
  cameraZoom+=(zoomScale[zoomLevel]-cameraZoom)*0.18f;
  worldDraw=1;
  for(int d=0;d<61;d++)for(int y=0;y<H;y++)for(int x=0;x<W;x++){
   if(depth(x,y)!=d)continue;
   float a=sx(x,y),b=sy(x,y);
   quad(g,a,b,15,8,col(180,205,195));
   if(tile[y][x]){
    room(g,x,y,tile[y][x]);
    if(furn[y][x])furniture(g,a,b+10,furn[y][x]);
    if(heldFurniture && x==px && y==py && tile[y][x]==4)furniture(g,a,b+10,heldFurniture);
    if(tile[y][x]==1 && nurses>0)actor(g,a-10,b+4,2,0);
    if(tile[y][x]==2 && doctors>0)actor(g,a-10,b+4,1,0);
    if(tile[y][x]==3 && nurses>0)actor(g,a-10,b+4,2,0);
   }
   if(x==px && y==py){
    quad(g,a,b+4,10,5,col(255,235,80));
   }
   for(int i=0;i<MAX_PAT;i++)if(pat[i].active && pat[i].x==x && pat[i].y==y){
    float off=(i%3-1)*4;
    actor(g,a+off,b+7,0,(tick+i)%2);
   }
  }
  {float a=sx(0,H-1),b=sy(0,H-1);
   quad(g,a,b+2,7,3,entrance_blocked()?col(220,80,70):col(65,220,125));
  }
  worldDraw=0;
  u64 white=col(235,245,245);
  rect(g,0,0,640,42,col(35,55,70));
  label(g,12,8,"CASH",2,white);number(g,55,8,money,2,col(80,220,145));
  label(g,155,8,"DOC",2,white);number(g,185,8,doctors,2,white);label(g,215,8,"NURSE",2,white);number(g,260,8,nurses,2,white);
  label(g,300,8,"CURED",2,white);number(g,350,8,treated,2,white);
  label(g,425,8,heldFurniture?"MOVE ITEM":paused?"PAUSE":fast?"FAST":"PLAY",2,white);
  label(g,505,8,roomcount(2)>0?"WARD OPEN":"BUILD CLINIC",2,white);
  label(g,12,28,"L2 R2 ZOOM",1,white);label(g,72,28,"R2 L1 R1 ROT",1,white);label(g,145,28,"ZOOM",1,white);number(g,170,28,(int)(zoomScale[zoomLevel]*100),1,white);number(g,195,28,viewRot*90,1,white);
  rect(g,0,386,300,24,col(35,55,70));
  if(paused || menu)label(g,8,393,"SIM PAUSED",2,white);
  else if(!roomcount(1))label(g,8,393,"BUILD RECEPTION",2,white);
  else if(entrance_blocked())label(g,8,393,"ENTRANCE BLOCKED",2,white);
  else if(!reception_reachable())label(g,8,393,"NO PATH TO RECEPTION",2,white);
  else {label(g,8,393,"PATIENTS",2,white);number(g,80,393,active_patients(),2,white);}
  rect(g,0,410,640,38,col(35,55,70));
  const char *names[7]={"RECEPTION","CLINIC","WARD","FLOOR","DESK","TABLE","BED"};
  for(int i=0;i<7;i++){
   int x=4+i*82;rect(g,x,416,78,25,i==mode?col(45,125,120):col(55,75,85));
   label(g,x+3,422,names[i],2,white);
  }
  number(g,583,422,cost[mode],2,white);

  if(menu){
   rect(g,175,90,290,260,col(32,49,65));label(g,195,105,"HOSPITAL MENU",3,white);
   const char *items[5]={"SAVE GAME","LOAD GAME","HIRE DOCTOR 200","HIRE NURSE 150","RESUME"};
   for(int i=0;i<5;i++){rect(g,190,135+i*36,260,30,i==choice?col(45,125,120):col(52,72,88));label(g,205,143+i*36,items[i],2,white);}
  }
  if(noticeTime>0){rect(g,160,365,320,30,col(35,55,70));label(g,205,373,notice==1?"SAVED":notice==2?"LOADED":notice==4?"HIRED":notice==5?"BUILD CLINIC FIRST":notice==6?"PLACE ITEM FIRST":notice==7?"ITEM PICKED UP":notice==8?"SPACE UNAVAILABLE":notice==9?"ITEM PLACED":"CARD ERROR",2,white);}
  gsKit_queue_exec(g);gsKit_sync_flip(g);gsKit_TexManager_nextFrame(g);
 }
 return 0;
}
