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
#include "balance_telemetry.h"
int clamp_reputation(int value){
 if(value<0)return 0;
 if(value>100)return 100;
 return value;
}
void reputation_change(int amount){
 game.reputation=clamp_reputation(game.reputation+amount);
}
int game_period_funding(void){return BALANCE_FUNDING_BASE+clamp_reputation(game.reputation)/BALANCE_FUNDING_REPUTATION_DIVISOR+BALANCE_FUNDING_PER_STAR*game_star_count();}
int game_upgrade_money(int room){return 400*(game.level[room]+1);}
int game_upgrade_research(int room){return 10*(game.level[room]+1);}
ActionResult game_upgrade(int room){
 if(room<0||room>=ROOM_TYPES)return ACT_BLOCKED;
 if(game.level[room]>=MAX_LEVEL)return ACT_MAX;
 if(room>0&&!(game.researchMask & (1<<3)))return ACT_NO_RESEARCH;
 if(game.research<game_upgrade_research(room))return ACT_NO_RESEARCH;
 if(game.money<game_upgrade_money(room))return ACT_NO_MONEY;
 game.money-=game_upgrade_money(room);game.research-=game_upgrade_research(room);
 game.level[room]++;audio_play(SFX_UPGRADE);return ACT_OK;
}
/* One project at a time. Research points earned from treatment still fund room upgrades. */
static const char *project_names[TECH_COUNT]={
 "DIAGNOSTICS","TRIAGE LAB","PATIENT CARE","WARD MEDICINE","WARD SYSTEMS","CARE NETWORK",
 "MACHINE OPTICS","EFFICIENT MACHINES","SERVICE SYSTEMS","STAFF ACADEMY","STAFF WELLNESS","EXPERT TRAINING"};
static const char *project_unlocks[TECH_COUNT]={
 "BROWS + BOUNCY DISEASES","MODERATE CARE FASTER","ROUTINE CARE FASTER",
 "PIXEL + MOON / ROOM UPGRADES","WARD CARE FASTER","WARD CARE FASTER",
 "CRITICAL / FASTER MACHINES","DIAGNOSIS FASTER","ALL CARE FASTER",
 "TRAINING +10 SKILL","STAFF FATIGUE REDUCED","TRAINING +15 SKILL"};
const char *game_research_name(int t){return t>=0&&t<TECH_COUNT?project_names[t]:"INVALID PROJECT";}
const char *game_research_unlock(int t){return t>=0&&t<TECH_COUNT?project_unlocks[t]:"";}
int game_research_cost(int t){static const int v[TECH_COUNT]={200,300,400,350,450,550,500,600,700,650,750,850};return t>=0&&t<TECH_COUNT?v[t]:0;}
int game_research_duration(int t){static const int v[TECH_COUNT]={30,40,50,45,55,65,60,70,80,75,85,95};return t>=0&&t<TECH_COUNT?v[t]:0;}
int game_research_available(int t){
 if(t<0||t>=TECH_COUNT||(game.researchMask&(1<<t)))return 0;
 return t%3==0 || (game.researchMask&(1<<(t-1)));
}
ActionResult game_start_project(int t){
 if(game.researchTime>0||!game_research_available(t))return ACT_BLOCKED;
 int cost=game_research_cost(t);
 if(game.money<cost)return ACT_NO_MONEY;
 game.money-=cost;game.researchProject=t;game.researchTime=game_research_duration(t);
 audio_play(SFX_UPGRADE);return ACT_OK;
}
ActionResult game_buy_research(void){
 for(int t=0;t<TECH_COUNT;t++)if(game_research_available(t))return game_start_project(t);
 return ACT_MAX;
}

void economy_research_tick(void){
 if(game.researchTime>0&&--game.researchTime==0){if(game.researchProject>=0&&game.researchProject<TECH_COUNT){game.researchMask|=1<<game.researchProject;game.tech++;balance_telemetry_research_complete();}game.researchProject=-1;audio_play(SFX_UPGRADE);}
}
void economy_payroll_tick(void){
 if(game.tick>0&&game.tick%60==0){
  int wages=game_total_salary(),funding=game_period_funding();
  game.money+=funding;
  if(game.money>=wages){game.money-=wages;game.eventNotice=14;}
  else{
   balance_telemetry_payroll_shortfall();game.money=0;game.eventNotice=15;
   for(int i=0;i<MAX_STAFF;i++){
    if(game.doctor_staff[i].active){game.doctor_staff[i].happiness-=2;if(game.doctor_staff[i].happiness<0)game.doctor_staff[i].happiness=0;}
    if(game.nurse_staff[i].active){game.nurse_staff[i].happiness-=2;if(game.nurse_staff[i].happiness<0)game.nurse_staff[i].happiness=0;}
   }
   reputation_change(-1);
  }
  game.eventNoticeTime=150;
 }
}

/* Hospital progression: three cumulative tiers, three goals per tier.
   Ratings reflect current hospital performance; no new save fields required. */
static const char *goal_names[9]={
 "BUILD RECEPTION","CURE PATIENTS","REPUTATION",
 "CURE PATIENTS","RESEARCH PROJECTS","REPUTATION",
 "CURE PATIENTS","RESEARCH PROJECTS","REPUTATION"
};
static const int goal_targets[9]={1,5,60,20,3,75,50,6,90};
const char *game_goal_name(int g){return g>=0&&g<9?goal_names[g]:"";}
int game_goal_target(int g){return g>=0&&g<9?goal_targets[g]:0;}
int game_goal_progress(int g){
 switch(g){
 case 0:return game_room_count(1)>0;
 case 1:case 3:case 6:return game.treated;
 case 2:case 5:case 8:return game.reputation;
 case 4:case 7:return game.tech;
 default:return 0;
 }
}
static int current_goal_stars(void){
 int stars=0;
 for(int tier=0;tier<3;tier++){
  for(int j=0;j<3;j++){
   int g=tier*3+j;
   if(game_goal_progress(g)<game_goal_target(g))return stars;
  }
  stars++;
 }
 return stars;
}

/* Stars are permanent once earned. Each tier pays its reward only once. */
int game_star_count(void){
 return game.earnedStars<0?0:game.earnedStars>3?3:game.earnedStars;
}
/* Each permanent star expands the staffing budget for each profession. */
int game_staff_limit(void){
 int stars=game_star_count();
 int limit=stars==3?8:4+stars;
 return limit<MAX_STAFF?limit:MAX_STAFF;
}
void economy_progression_tick(void){
 static const int rewards[3]={300,600,1000};
 int eligible=current_goal_stars();
 while(game.earnedStars<eligible && game.earnedStars<3){
  int tier=game.earnedStars++;
  balance_telemetry_star();
  game.money+=rewards[tier];
  game.eventNotice=16+tier;game.eventNoticeTime=150;
  audio_play(SFX_UPGRADE);
 }
}
