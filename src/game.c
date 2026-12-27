#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "patient.h"
#include "staff.h"
#include "events.h"
#include "economy.h"
#include "fx.h"
#include "audio.h"
Game game;
/* One friendly ghost at a time. */
static int ghostLife,ghostX,ghostY;
void ghost_from_angry_patient(const Patient *p){
 if(ghostLife>0 || p->x<0 || p->x>=W || p->y<0 || p->y>=H)return;
 if(random_next()%100u<20u){ghostX=p->x;ghostY=p->y;ghostLife=90;}
}
int game_ghost(int *x,int *y){if(x)*x=ghostX;if(y)*y=ghostY;return ghostLife;}
int game_room_comfort(void){
 int lounge=game_room_count(4),up=game.level[0]+game.level[1]+game.level[2];
 int v=game_cleanliness()/2+up*8+(lounge>3?3:lounge)*5;
 return v>100?100:v;
}
/* Local prestige: upgrades, dedicated adjacent decor, cleanliness and condition. */
/* Tile 1..3 is a room anchor. 6..8 are its 2x2 footprint.
   4 is lounge; 5,9,10 are independent decorations. */
int game_room_anchor(int x,int y,int *ax,int *ay){
 if(x<0||x>=W||y<0||y>=H)return 0;
 int t=game.tile[y][x];
 if(t>=1&&t<=4){if(ax)*ax=x;if(ay)*ay=y;return t;}
 if(t<6||t>8)return 0;
 int base=t-5;
 for(int dy=0;dy<=1;dy++)for(int dx=0;dx<=1;dx++){
  int a=x-dx,b=y-dy;
  if(a<0||b<0||a+1>=W||b+1>=H)continue;
  if(game.tile[b][a]==base&&game.tile[b][a+1]==t&&game.tile[b+1][a]==t&&game.tile[b+1][a+1]==t){
   if(ax)*ax=a;if(ay)*ay=b;return base;
  }
 }
 return 0;
}
static int decor_tile(int t){return t==5||t==9||t==10;}
int game_room_prestige(int x,int y){
 int ax,ay,t=game_room_anchor(x,y,&ax,&ay);
 if(!t)return 0;
 int size=(ax+1<W&&game.tile[ay][ax+1]==t+5&&t<=3)?2:1;
 int score=1+(t<=ROOM_TYPES?game.level[t-1]:0),decor=0;
 for(int yy=ay-1;yy<=ay+size;yy++)for(int xx=ax-1;xx<=ax+size;xx++){
  if(xx<0||xx>=W||yy<0||yy>=H)continue;
  if((xx>=ax&&xx<ax+size&&(yy==ay-1||yy==ay+size))||
     (yy>=ay&&yy<ay+size&&(xx==ax-1||xx==ax+size)))if(decor_tile(game.tile[yy][xx]))decor++;
 }
 score+=decor>2?2:decor;
 if(size==2)score++;
 if(game.dirt[ay][ax]>=35)score--;
 if(game.broken[ay][ax])score--;
 return score<1?1:score>5?5:score;
}
int game_cleanliness(void){int total=0;for(int y=0;y<H;y++)for(int x=0;x<W;x++)total+=game.dirt[y][x];int score=100-total/(W*H);return score<0?0:score;}
const int build_cost[7]={100,250,350,25,40,55,65};
const int dx[4]={1,-1,0,0},dy[4]={0,0,1,-1};

void game_init(void){
 ghostLife=0;memset(&game,0,sizeof(game));game.researchProject=-1;game_queue_reset();
 game.px=5;game.py=5;game.money=1500;game.doctors=1;game.nurses=1;
 game.doctor_staff[0].active=1;game.doctor_staff[0].skill=50;game.doctor_staff[0].salary=80;game.doctor_staff[0].happiness=100;
 game.nurse_staff[0].active=1;game.nurse_staff[0].skill=50;game.nurse_staff[0].salary=60;game.nurse_staff[0].happiness=100;
 game.reputation=50;game.eventWait=180;game.eventSeed=0x51a7u;game.nextTicket=1;
}
int game_room_count(int type){
 int n=0;for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(game.tile[y][x]==type)n++;
 return n;
}
int game_layout_big(int x,int y){
 int ax,ay,t=game_room_anchor(x,y,&ax,&ay);
 return (t==2||t==3)&&ax+1<W&&game.tile[ay][ax+1]==t+5;
}
static void layout_default(int x,int y){
 game.furniture[y][x]=1;game.rotation[y][x]=0;
 game.furniture[y+1][x+1]=1;game.rotation[y+1][x+1]=0;
 game.door[y+1][x]=4;
}
void game_layout_defaults(void){
 memset(game.furniture,0,sizeof(game.furniture));memset(game.rotation,0,sizeof(game.rotation));memset(game.door,0,sizeof(game.door));
 for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(game_layout_big(x,y)){
  int ax,ay;game_room_anchor(x,y,&ax,&ay);
  if(x==ax&&y==ay)layout_default(x,y);
 }
}
int service_type(int x,int y){
 int ax,ay,t=game_room_anchor(x,y,&ax,&ay);
 if(!t)return 0;
 if(game_layout_big(x,y))return game.furniture[y][x]==1?t:0;
 return x==ax&&y==ay?t:0;
}
int floor_tile(int x,int y){
 int t=game.tile[y][x];
 return t==0||t==4||(game_layout_big(x,y)&&game.furniture[y][x]==0);
}
int can_cross(int x,int y,int nx,int ny){
 int ax,ay,bx,by;
 int a=game_room_anchor(x,y,&ax,&ay),b=game_room_anchor(nx,ny,&bx,&by);
 int bigA=game_layout_big(x,y),bigB=game_layout_big(nx,ny);
 if(bigA&&bigB&&ax==bx&&ay==by)return 1;
 int dir=nx>x?2:nx<x?4:ny>y?3:1;
 if(bigA&&game.door[y][x]!=dir)return 0;
 if(bigB&&game.door[ny][nx]!=((dir+1)%4+1))return 0;
 return 1;
}
/* Find the nearest unoccupied entry/corridor tile. Patients must not spawn
   on top of one another when several arrivals happen close together. */
static void janitor_step(void){
 int q[W*H],first[W*H],dist[W*H],seen[W*H];
 for(int j=0;j<MAX_JANITORS;j++)if(game.janitor[j].active){Janitor *a=&game.janitor[j];
  if(a->x<0||a->x>=W||a->y<0||a->y>=H||!floor_tile(a->x,a->y)){a->x=0;a->y=H-1;}
  int start=a->y*W+a->x,head=0,tail=0,best=-1,bestScore=0x3fffffff;
  for(int n=0;n<W*H;n++){seen[n]=0;first[n]=-1;dist[n]=-1;}
  q[tail++]=start;seen[start]=1;first[start]=start;dist[start]=0;
  while(head<tail){int v=q[head++],x=v%W,y=v/W;
   if(game.dirt[y][x]>0 || (ghostLife>0&&x==ghostX&&y==ghostY)){int score=dist[v]*20+((ghostLife>0&&x==ghostX&&y==ghostY)?-20:(100-game.dirt[y][x]));if(score<bestScore){bestScore=score;best=v;}}
   for(int k=0;k<4;k++){int nx=x+dx[k],ny=y+dy[k];if(nx<0||nx>=W||ny<0||ny>=H||!floor_tile(nx,ny)||!can_cross(x,y,nx,ny))continue;int n=ny*W+nx;if(seen[n])continue;seen[n]=1;first[n]=v==start?n:first[v];dist[n]=dist[v]+1;q[tail++]=n;}
  }
  if(best>=0){int bx=best%W,by=best/W;if(best==start){if(ghostLife>0&&bx==ghostX&&by==ghostY)ghostLife=0;int clean=game.dirt[by][bx]>18?18:game.dirt[by][bx];game.dirt[by][bx]-=clean;}else{int step=first[best];if(step>=0){a->x=step%W;a->y=step/W;}}}
  if(a->fatigue<100)a->fatigue++;if(a->fatigue>0&&game.tick%6==0)a->fatigue--;
 }
}
void game_step(void){
 patient_feedback_tick();
 if(game.paused)return;
 if(++game.frame<(game.fast?6:12))return;
 game.frame=0;game.tick++;
 if(ghostLife>0){
  ghostLife--;
  if(ghostLife>0 && game.tick%3==0){
   int k=(game.tick/3)%4,nx=ghostX+dx[k],ny=ghostY+dy[k];
   if(nx>=0&&nx<W&&ny>=0&&ny<H){ghostX=nx;ghostY=ny;}
  }
  if(ghostLife>0 && game.tick%12==0){
   for(int i=0;i<MAX_PAT;i++){Patient *p=&game.pat[i];
    if(p->active&&p->stage<3&&abs(p->x-ghostX)+abs(p->y-ghostY)<=1&&p->satisfaction>0){p->satisfaction--;patient_mood(p);}
   }
   for(int i=0;i<MAX_STAFF;i++){
    StaffMember *d=&game.doctor_staff[i],*n=&game.nurse_staff[i];
    StaffExtra *de=&game.doctor_extra[i],*ne=&game.nurse_extra[i];
    if(d->active&&d->happiness>0&&de->x>=0&&abs(de->x-ghostX)+abs(de->y-ghostY)<=1)d->happiness--;
    if(n->active&&n->happiness>0&&ne->x>=0&&abs(ne->x-ghostX)+abs(ne->y-ghostY)<=1)n->happiness--;
   }
  }
 }
 economy_research_tick();
 staff_begin_tick(game.doctor_staff,0);staff_begin_tick(game.nurse_staff,1);
 if(game.tick%4==0)for(int i=0;i<MAX_PAT;i++)if(game.pat[i].active){int x=game.pat[i].x,y=game.pat[i].y;if(x>=0&&x<W&&y>=0&&y<H&&floor_tile(x,y)&&game.dirt[y][x]<100)game.dirt[y][x]++;}
 janitor_step();
 economy_payroll_tick();
 patient_arrivals_tick();
 events_tick();
 if(game.outage>0)return;
 patient_step();
}
ActionResult game_build(void){return game_build_size(1);}
ActionResult game_build_size(int size){
 int x=game.px,y=game.py,m=game.mode;
 if(m<0||m>6)return ACT_BLOCKED;
 if((m==1||m==2)&&game_room_count(1)<1)return ACT_NEED_CLINIC;
 if(m==2&&game_room_count(2)<1)return ACT_NEED_CLINIC;
 int n=(size==2&&(m==1||m==2))?2:1;
 if(x+n>W||y+n>H)return ACT_BLOCKED;
 for(int yy=y;yy<y+n;yy++)for(int xx=x;xx<x+n;xx++){
  if(game.tile[yy][xx])return ACT_BLOCKED;
  /* Keep the exterior approach of every movable doorway clear. */
  for(int yy2=0;yy2<H;yy2++)for(int xx2=0;xx2<W;xx2++){
   int d=game.door[yy2][xx2];if(!d)continue;
   int nx=xx2+(d==2)-(d==4),ny=yy2+(d==3)-(d==1);
   if(nx==xx&&ny==yy)return ACT_BLOCKED;
  }
  if(game_patient_uses(xx,yy))return ACT_PATIENT_HERE;
 }
 /* Keep the entrance anchor reachable from at least one side. */
 if(n==2 && !(x>0&&floor_tile(x-1,y+1)))return ACT_BLOCKED;
 if(game.money<build_cost[m]*n*n)return ACT_NO_MONEY;
 int t=m<5?m+1:m+4;
 for(int yy=y;yy<y+n;yy++)for(int xx=x;xx<x+n;xx++)game.tile[yy][xx]=(xx==x&&yy==y)?t:t+5;
 if(n==2)layout_default(x,y);
 game.money-=build_cost[m]*n*n;audio_play(SFX_BUILD);return ACT_OK;
}
ActionResult game_sell(void){
 int x=game.px,y=game.py,t=game.tile[y][x],ax=x,ay=y;
 if(!t)return ACT_BLOCKED;
 int room=game_room_anchor(x,y,&ax,&ay);
 if(room)t=room;
 int n=(room>=1&&room<=3&&ax+1<W&&game.tile[ay][ax+1]==room+5)?2:1;
 for(int yy=ay;yy<ay+n;yy++)for(int xx=ax;xx<ax+n;xx++)if(game_patient_uses(xx,yy))return ACT_PATIENT_HERE;
 if(t==1&&game_room_count(1)==1&&(game_room_count(2)>0||game_room_count(3)>0))return ACT_NEED_CLINIC;
 int mode=t<=5?t-1:t-4;
 if(mode<0||mode>=7)return ACT_BLOCKED;
 for(int yy=ay;yy<ay+n;yy++)for(int xx=ax;xx<ax+n;xx++){game.tile[yy][xx]=0;game.broken[yy][xx]=0;game.furniture[yy][xx]=0;game.rotation[yy][xx]=0;game.door[yy][xx]=0;}
 game.money+=build_cost[mode]*n*n/2;audio_play(SFX_SELL);return ACT_OK;
}
int game_repair(void){
 int x=game.px,y=game.py;
 if(!game.broken[y][x])return 0;
 if(game.money<100)return -1;
 game.money-=100;game.broken[y][x]=0;audio_play(SFX_REPAIR);return 1;
}
