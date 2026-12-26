#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "fx.h"
#include "audio.h"

Game game;
const int build_cost[4]={100,250,350,25};

void game_init(void){
 memset(&game,0,sizeof(game));
 game.px=5;game.py=5;game.money=1500;game.doctors=1;game.nurses=1;
}
int game_room_count(int type){
 int n=0;
 for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(game.tile[y][x]==type)n++;
 return n;
}
/* Breadth-first path to the nearest reachable room of a type.
 * Other rooms are obstacles. */
static int route(Patient *p,int type,int move){
 int q[W*H],first[W*H],head=0,tail=0;
 int start=p->y*W+p->x;
 for(int i=0;i<W*H;i++)first[i]=-1;
 first[start]=start;q[tail++]=start;
 static const int dx[4]={1,-1,0,0},dy[4]={0,0,1,-1};
 while(head<tail){
  int v=q[head++],x=v%W,y=v/W;
  if(game.tile[y][x]==type){
   p->tx=x;p->ty=y;
   if(move && v!=start){int n=first[v];p->x=n%W;p->y=n/W;}
   return 1;
  }
  for(int k=0;k<4;k++){
   int nx=x+dx[k],ny=y+dy[k];
   if(nx<0||nx>=W||ny<0||ny>=H)continue;
   int n=ny*W+nx;
   if(first[n]>=0)continue;
   if(game.tile[ny][nx] && game.tile[ny][nx]!=4 && game.tile[ny][nx]!=type)continue;
   first[n]=v==start?n:first[v];q[tail++]=n;
  }
 }
 return 0;
}
static void spawn_patient(void){
 for(int i=0;i<MAX_PAT;i++)if(!game.pat[i].active){
  Patient p={0};
  p.x=0;p.y=H-1;p.disease=i%DISEASES;
  if(route(&p,1,0)){p.active=1;game.pat[i]=p;}
  break;
 }
}
/* Ticks needed, after upgrades, shared between the staff. */
static int duration(int work,int level,int staff){
 work-=level;
 if(work<1)work=1;
 return (work+staff-1)/staff;
}
static void cure(Patient *p){
 int pay=150+p->disease*50+game.level[2]*50;
 game.money+=pay;game.treated++;game.research+=1+p->disease;
 p->stage=3;p->wait=0;
 fx_money(p->x+.5f,p->y+.5f,pay);
 audio_play(SFX_CASH);
}
void game_step(void){
 if(game.paused)return;
 if(++game.frame<(game.fast?6:12))return;
 game.frame=0;
 game.tick++;
 if(++game.spawn>=8-game.level[0]){game.spawn=0;spawn_patient();}
 for(int i=0;i<MAX_PAT;i++){
  Patient *p=&game.pat[i];
  if(!p->active)continue;
  if(p->stage==3){p->active=0;continue;}
  int ox=p->x,oy=p->y;
  if(!route(p,p->stage+1,1)){p->wait=0;continue;}
  if(p->x!=p->tx || p->y!=p->ty || ox!=p->x || oy!=p->y){p->wait=0;continue;}
  if(p->stage==0){p->stage=1;p->wait=0;}
  else if(p->stage==1 && game.doctors>0){
   if(++p->wait>=duration(4+p->disease*2,game.level[1],game.doctors)){p->stage=2;p->wait=0;}
  }else if(p->stage==2 && game.nurses>0){
   if(++p->wait>=duration(5+p->disease*3,game.level[2],game.nurses))cure(p);
  }
 }
}
static int patient_on(int x,int y){
 for(int i=0;i<MAX_PAT;i++)
  if(game.pat[i].active && game.pat[i].x==x && game.pat[i].y==y)return 1;
 return 0;
}
ActionResult game_build(void){
 int x=game.px,y=game.py,m=game.mode;
 if(m==2 && game_room_count(2)<1)return ACT_NEED_CLINIC;
 if(game.tile[y][x])return ACT_BLOCKED;
 /* floor is walkable, so it may be laid under a patient */
 if(m!=3 && patient_on(x,y))return ACT_PATIENT_HERE;
 if(game.money<build_cost[m])return ACT_NO_MONEY;
 game.tile[y][x]=m+1;game.money-=build_cost[m];
 return ACT_OK;
}
ActionResult game_sell(void){
 int x=game.px,y=game.py,t=game.tile[y][x];
 if(!t)return ACT_BLOCKED;
 for(int i=0;i<MAX_PAT;i++){
  const Patient *p=&game.pat[i];
  if(p->active && ((p->x==x && p->y==y)||(p->tx==x && p->ty==y)))return ACT_PATIENT_HERE;
 }
 game.tile[y][x]=0;game.money+=build_cost[t-1]/2;
 return ACT_OK;
}
ActionResult game_hire(int nurse){
 int *count=nurse?&game.nurses:&game.doctors;
 int price=nurse?150:200;
 if(*count>=MAX_STAFF)return ACT_MAX;
 if(game.money<price)return ACT_NO_MONEY;
 game.money-=price;(*count)++;
 return ACT_OK;
}
int game_upgrade_money(int room){return 400*(game.level[room]+1);}
int game_upgrade_research(int room){return 10*(game.level[room]+1);}
ActionResult game_upgrade(int room){
 if(game.level[room]>=MAX_LEVEL)return ACT_MAX;
 if(game.research<game_upgrade_research(room))return ACT_NO_RESEARCH;
 if(game.money<game_upgrade_money(room))return ACT_NO_MONEY;
 game.money-=game_upgrade_money(room);
 game.research-=game_upgrade_research(room);
 game.level[room]++;
 return ACT_OK;
}
