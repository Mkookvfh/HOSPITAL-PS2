/* Environmental simulation: ghosts, cleanliness, comfort and janitor work. */
#include <stdlib.h>
#include "game.h"
#include "environment.h"
#include "patient.h"
#include "construction.h"
#include "events.h"
#include "balance.h"

static int ghostLife,ghostX,ghostY;

void environment_init(void){ghostLife=0;}

void ghost_from_angry_patient(const Patient *p){
 if(ghostLife>0 || p->x<0 || p->x>=W || p->y<0 || p->y>=H)return;
 if(random_next()%100u<BALANCE_GHOST_CHANCE_PERCENT){ghostX=p->x;ghostY=p->y;ghostLife=BALANCE_GHOST_LIFETIME;}
}
int game_ghost(int *x,int *y){if(x)*x=ghostX;if(y)*y=ghostY;return ghostLife;}

int game_room_comfort(void){
 int lounge=game_room_count(4),up=game.level[0]+game.level[1]+game.level[2];
 int v=game_cleanliness()/2+up*6+(lounge>3?3:lounge)*5;
 return v>100?100:v;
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
 if(game.dirt[ay][ax]>=BALANCE_DIRT_PATIENCE_THRESHOLD)score--;
 if(game.broken[ay][ax])score--;
 return score<1?1:score>5?5:score;
}

int game_cleanliness(void){int total=0;for(int y=0;y<H;y++)for(int x=0;x<W;x++)total+=game.dirt[y][x];int score=100-total/(W*H);return score<0?0:score;}

void environment_janitor_step(void){
 int q[W*H],first[W*H],dist[W*H],seen[W*H];
 for(int j=0;j<MAX_JANITORS;j++)if(game.janitor[j].active){Janitor *a=&game.janitor[j];
  if(a->x<0||a->x>=W||a->y<0||a->y>=H||!floor_tile(a->x,a->y)){a->x=0;a->y=H-1;}
  int start=a->y*W+a->x,head=0,tail=0,best=-1,bestScore=0x3fffffff;
  for(int n=0;n<W*H;n++){seen[n]=0;first[n]=-1;dist[n]=-1;}
  q[tail++]=start;seen[start]=1;first[start]=start;dist[start]=0;
  while(head<tail){int v=q[head++],x=v%W,y=v/W;
   if(game.dirt[y][x]>0 || (ghostLife>0&&x==ghostX&&y==ghostY)){int score=dist[v]*20+((ghostLife>0&&x==ghostX&&y==ghostY)?-20:(100-game.dirt[y][x]));if(score<bestScore){bestScore=score;best=v;}}
   for(int k=0;k<4;k++){int nx=x+map_direction_x(k),ny=y+map_direction_y(k);if(nx<0||nx>=W||ny<0||ny>=H||!floor_tile(nx,ny)||!can_cross(x,y,nx,ny))continue;int n=ny*W+nx;if(seen[n])continue;seen[n]=1;first[n]=v==start?n:first[v];dist[n]=dist[v]+1;q[tail++]=n;}
  }
  if(best>=0){int bx=best%W,by=best/W;if(best==start){if(ghostLife>0&&bx==ghostX&&by==ghostY)ghostLife=0;int clean=game.dirt[by][bx]>18?18:game.dirt[by][bx];game.dirt[by][bx]-=clean;}else{int step=first[best];if(step>=0){a->x=step%W;a->y=step/W;}}}
  if(a->fatigue<100)a->fatigue++;if(a->fatigue>0&&game.tick%6==0)a->fatigue--;
 }
}

void environment_ghost_tick(void){
 if(ghostLife<=0)return;
 ghostLife--;
 if(ghostLife>0 && game.tick%3==0){
  int k=(game.tick/3)%4,nx=ghostX+map_direction_x(k),ny=ghostY+map_direction_y(k);
  if(nx>=0&&nx<W&&ny>=0&&ny<H){ghostX=nx;ghostY=ny;}
 }
 if(ghostLife>0 && game.tick%BALANCE_GHOST_EFFECT_INTERVAL==0){
  for(int i=0;i<MAX_PAT;i++){
   Patient *p=&game.pat[i];
   if(p->active&&p->stage<3&&abs(p->x-ghostX)+abs(p->y-ghostY)<=1&&p->satisfaction>0){
    p->satisfaction--;
    patient_mood(p);
   }
  }
  for(int i=0;i<MAX_STAFF;i++){
   StaffMember *d=&game.doctor_staff[i],*n=&game.nurse_staff[i];
   StaffExtra *de=&game.doctor_extra[i],*ne=&game.nurse_extra[i];
   if(d->active&&d->happiness>0&&de->x>=0&&abs(de->x-ghostX)+abs(de->y-ghostY)<=1)d->happiness--;
   if(n->active&&n->happiness>0&&ne->x>=0&&abs(ne->x-ghostX)+abs(ne->y-ghostY)<=1)n->happiness--;
  }
 }
}

void environment_dirt_tick(void){
 if(game.tick%4==0)for(int i=0;i<MAX_PAT;i++)if(game.pat[i].active){
  int x=game.pat[i].x,y=game.pat[i].y;
  if(x>=0&&x<W&&y>=0&&y<H&&floor_tile(x,y)&&game.dirt[y][x]<100)game.dirt[y][x]++;
 }
}
