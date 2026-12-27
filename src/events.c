#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "patient.h"
#include "staff.h"
#include "events.h"
#include "economy.h"
#include "fx.h"
#include "audio.h"
#include "balance.h"
unsigned int random_next(void){
 game.eventSeed=game.eventSeed*1664525u+1013904223u;
 return game.eventSeed>>8;
}
int game_emergency_progress(void){
 int n=game.treated-game.emergencyStart;
 return n<0?0:n>3?3:n;
}
void events_tick(void){
 if(game.emergencyResult==1){
  if(game.emergencyTime>0)game.emergencyTime--;
  if(game_emergency_progress()>=3){
   game.emergencyResult=2;game.emergencyTime=0;game.money+=250;
   game.eventNotice=19;game.eventNoticeTime=150;audio_play(SFX_UPGRADE);
  }else if(game.emergencyTime<=0){
   game.emergencyResult=3;game.eventNotice=20;game.eventNoticeTime=150;
  }
 }
 if(game.eventNoticeTime>0)game.eventNoticeTime--;
 if(game.outage>0){if(--game.outage==0){game.eventNotice=6;game.eventNoticeTime=150;audio_play(SFX_POWER_ON);}return;}
 if(game.eventWait>0&&--game.eventWait>0)return;
 game.eventWait=BALANCE_EVENT_WAIT_MIN+(int)(random_next()%BALANCE_EVENT_WAIT_SPREAD);
 switch(random_next()%5u){
 case 0: game.outage=40+(int)(random_next()%21u);game.eventNotice=1;game.eventNoticeTime=150;audio_play(SFX_POWER_OUT);break;
 case 1:{
  int count=3+(int)(random_next()%3u),added=0;
  for(int n=0;n<count;n++){int before=game_active_patients();spawn_patient(0,1);if(game_active_patients()>before)added++;}
  if(added>=3&&game.emergencyResult!=1){game.emergencyResult=1;game.emergencyTime=120;game.emergencyStart=game.treated;}
  game.eventNotice=added?2:7;game.eventNoticeTime=150;break;
 }
 case 2:{int before=game_active_patients();spawn_patient(1,1);if(game_active_patients()>before){game.eventNotice=3;audio_play(SFX_VIP);}else game.eventNotice=7;game.eventNoticeTime=150;break;}
 case 3:{
  int rooms[W*H],n=0;
  for(int y=0;y<H;y++)for(int x=0;x<W;x++)if((game.tile[y][x]==2||game.tile[y][x]==3)&&!game.broken[y][x])rooms[n++]=y*W+x;
  if(n){int v=rooms[random_next()%(unsigned)n];game.broken[v/W][v%W]=1;game.eventNotice=4;game.eventNoticeTime=150;audio_play(SFX_FAILURE);}break;
 }
 default:reputation_change(3);game.eventNotice=5;game.eventNoticeTime=150;audio_play(SFX_REPUTATION);break;
 }
}
