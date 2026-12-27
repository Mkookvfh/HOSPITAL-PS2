/* Core game state initialization and deterministic simulation orchestration. */
#include <string.h>
#include "game.h"
#include "patient.h"
#include "staff.h"
#include "events.h"
#include "economy.h"
#include "environment.h"

Game game;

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

const int dx[4]={1,-1,0,0},dy[4]={0,0,1,-1};

void game_init(void){
 environment_init();memset(&game,0,sizeof(game));game.researchProject=-1;game_queue_reset();
 game.px=5;game.py=5;game.money=1500;game.doctors=1;game.nurses=1;
 game.doctor_staff[0].active=1;game.doctor_staff[0].skill=50;game.doctor_staff[0].salary=80;game.doctor_staff[0].happiness=100;
 game.nurse_staff[0].active=1;game.nurse_staff[0].skill=50;game.nurse_staff[0].salary=60;game.nurse_staff[0].happiness=100;
 game.reputation=50;game.eventWait=180;game.eventSeed=0x51a7u;game.nextTicket=1;
}

int game_room_count(int type){
 int n=0;for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(game.tile[y][x]==type)n++;
 return n;
}

void game_step(void){
 patient_feedback_tick();
 if(game.paused)return;
 if(++game.frame<(game.fast?6:12))return;
 game.frame=0;
 game.tick++;

 environment_ghost_tick();
 economy_research_tick();
 staff_begin_tick(game.doctor_staff,0);
 staff_begin_tick(game.nurse_staff,1);
 environment_dirt_tick();
 environment_janitor_step();
 economy_progression_tick();
 economy_payroll_tick();
 patient_arrivals_tick();
 events_tick();
 if(game.outage>0)return;
 patient_step();
}
