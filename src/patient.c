#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "patient.h"
#include "patient_queue.h"
#include "construction.h"
#include "environment.h"
#include "staff.h"
#include "events.h"
#include "economy.h"
#include "fx.h"
#include "audio.h"
#include "balance.h"
#include "balance_telemetry.h"
static int retryTicks[MAX_PAT];
static int patientQueueRoom[MAX_PAT]; /* transient room grouping for 3D queue labels */
int game_patient_retry_ticks(int slot){return slot>=0&&slot<MAX_PAT?retryTicks[slot]:0;}
int game_queue_room(int slot){return slot>=0&&slot<MAX_PAT?patientQueueRoom[slot]:0;}
int game_queue_count(int roomType){int n=0,stage=roomType-1;for(int i=0;i<MAX_PAT;i++)if(game.pat[i].active&&game.pat[i].queue&&game.pat[i].stage==stage)n++;return n;}
int game_patient_happiness(int slot){return slot>=0&&slot<MAX_PAT&&game.pat[slot].active?game.pat[slot].satisfaction:0;}
void game_queue_reset(void){
 memset(patientQueueRoom,0,sizeof(patientQueueRoom));
 memset(retryTicks,0,sizeof(retryTicks));
 staff_queue_reset();
}
void patient_feedback_tick(void){
 for(int i=0;i<MAX_PAT;i++)if(retryTicks[i]>0)retryTicks[i]--;
}
/* Disease data schema: id is the stable enum index; diagnosticRooms is a
   bitmask of existing room types required before the illness can appear. */
typedef struct {
 const char *name,*description,*symptom,*treatment,*announcement;
 int room,diagnosticRooms,baseTime,baseCost,cureFee,severity,patienceDrain;
 int contagious,minReputation,minUpgradePoints,diagnosisThreshold,diagnosisSteps;
} DiseaseDef;
static const DiseaseDef diseaseDefs[DISEASES]={
 {"อาการทั่วไป","ผู้ป่วยคิดว่าอาจไม่มีอะไรผิดปกติ",
  "เครื่องหมายถูกสีเขียวขนาดเล็ก","พลาสเตอร์และชาสมุนไพร","พบผู้ป่วยอาการทั่วไป",
  3,DIAG_RECEPTION,5,25,120,1,1,0,0,0,60,1},
 {"คิ้วไม่สามัคคี","คิ้วทั้งสองข้างเริ่มขยับไปคนละทิศ",
  "คิ้วข้างหนึ่งชี้ขึ้น อีกข้างชี้ไปที่เครื่องขนม","ส้อมเสียงจัดทรงคิ้ว","พบอาการคิ้วไม่สามัคคี",
  3,DIAG_RECEPTION|DIAG_CLINIC,8,45,220,2,1,0,20,1,70,1},
 {"โรคพิกเซลย้อนยุค","ร่างกายผู้ป่วยเริ่มกลายเป็นภาพพิกเซล",
  "มีลายพิกเซลและขอบกะพริบ","เครื่องปรับพิกเซล","โรคพิกเซลต้องเข้าห้องรักษา",
  3,DIAG_RECEPTION|DIAG_CLINIC|DIAG_WARD,12,100,420,3,2,0,40,2,85,2},
 {"อาการวิกฤต","อาการหายากที่คิดว่าตัวเองเป็นผู้จัดการโรงพยาบาล",
  "มีสัญลักษณ์เตือนสีแดงเหนือศีรษะ","เครื่องพยุงฉุกเฉิน","แจ้งเตือนผู้ป่วยอาการวิกฤต",
  3,DIAG_RECEPTION|DIAG_CLINIC|DIAG_WARD,17,180,760,4,3,1,75,4,95,2},
 {"สมองเด้งดึ๋ง","ความคิดของผู้ป่วยมาถึงก่อนศีรษะเล็กน้อย",
  "ศีรษะเด้งและเดินอย่างร่าเริง","หมวกกันกระแทกปรับสปริง","พบผู้ป่วยสมองเด้งดึ๋ง",
  3,DIAG_RECEPTION|DIAG_CLINIC,7,40,190,2,1,0,30,1,75,1},
 {"ไข้แสงจันทร์","ผู้ป่วยเรืองแสงและคิดว่าโคมไฟทุกดวงคือดวงจันทร์",
  "มีแสงคล้ายหลอดไฟลอยเหนือศีรษะ","เครื่องปรับสมดุลแสงจันทร์","พบผู้ป่วยไข้แสงจันทร์",
  3,DIAG_RECEPTION|DIAG_CLINIC|DIAG_WARD,10,85,360,3,2,0,60,3,90,2}
};
const char *game_disease_name(int d){return d>=0&&d<DISEASES?diseaseDefs[d].name:"ไม่ทราบอาการ";}
int game_disease_room(int d){return d>=0&&d<DISEASES?diseaseDefs[d].room:2;}
int game_disease_base_time(int d){return d>=0&&d<DISEASES?diseaseDefs[d].baseTime:5;}
int game_disease_reward(int d){return d>=0&&d<DISEASES?diseaseDefs[d].cureFee:100;}
int game_disease_contagious(int d){return d>=0&&d<DISEASES?diseaseDefs[d].contagious:0;}
const char *game_disease_description(int d){return d>=0&&d<DISEASES?diseaseDefs[d].description:"No diagnosis available.";}
const char *game_disease_symptom(int d){return d>=0&&d<DISEASES?diseaseDefs[d].symptom:"Unknown symptom.";}
const char *game_disease_treatment(int d){return d>=0&&d<DISEASES?diseaseDefs[d].treatment:"General treatment";}
const char *game_disease_announcement(int d){return d>=0&&d<DISEASES?diseaseDefs[d].announcement:"ผู้ป่วยมาถึงแล้ว";}
int game_disease_diagnostic_mask(int d){return d>=0&&d<DISEASES?diseaseDefs[d].diagnosticRooms:DIAG_RECEPTION;}
int game_disease_diagnosis_threshold(int d){return d>=0&&d<DISEASES?diseaseDefs[d].diagnosisThreshold:60;}
int game_disease_diagnosis_steps(int d){return d>=0&&d<DISEASES?diseaseDefs[d].diagnosisSteps:1;}
int game_disease_cost(int d){return d>=0&&d<DISEASES?diseaseDefs[d].baseCost:25;}
int game_disease_severity(int d){return d>=0&&d<DISEASES?diseaseDefs[d].severity:1;}
int game_disease_patience_drain(int d){return d>=0&&d<DISEASES?diseaseDefs[d].patienceDrain:1;}
int game_disease_unlocked(int d){
 if(d<0||d>=DISEASES)return 0;
 if((d==DISEASE_MODERATE||d==DISEASE_BOUNCY)&&!(game.researchMask & (1<<0)))return 0;
 if((d==DISEASE_COMPLEX||d==DISEASE_WARD_ONLY)&&!(game.researchMask & (1<<3)))return 0;
 if(d==DISEASE_CRITICAL&&!(game.researchMask & (1<<6)))return 0;
 const DiseaseDef *def=&diseaseDefs[d];int upgrades=game.level[0]+game.level[1]+game.level[2];
 if(game.reputation<def->minReputation||upgrades<def->minUpgradePoints)return 0;
 if((def->diagnosticRooms&DIAG_RECEPTION)&&game_room_count(1)<1)return 0;
 if((def->diagnosticRooms&DIAG_CLINIC)&&game_room_count(2)<1)return 0;
 if((def->diagnosticRooms&DIAG_WARD)&&game_room_count(3)<1)return 0;
 return 1;
}
const char *game_patient_bark(int slot){
 if(slot<0||slot>=MAX_PAT||!game.pat[slot].active)return "";
 const Patient *p=&game.pat[slot];
 if(p->mood==3)return "โกรธ";
 if(p->mood==2)return "ช่วยด้วย";
 if(p->wait>18)return "กำลังรอ";
 switch(p->disease){case DISEASE_MODERATE:return "เอ๊ะ";case DISEASE_COMPLEX:return "พิกเซล";case DISEASE_CRITICAL:return "ฉุกเฉิน";case DISEASE_BOUNCY:return "เด้งดึ๋ง";case DISEASE_WARD_ONLY:return "เรืองแสง";default:return "ปกติดี";}
}
int game_active_patients(void){
 int n=0;for(int i=0;i<MAX_PAT;i++)if(game.pat[i].active)n++;return n;
}
static int occupied(int x,int y,const Patient *self){
 for(int i=0;i<MAX_PAT;i++){Patient *p=&game.pat[i];if(p->active&&p!=self&&((p->x==x&&p->y==y)||(p->tx==x&&p->ty==y)))return 1;}
 return 0;
}
int game_patient_uses(int x,int y){
 for(int i=0;i<MAX_PAT;i++){Patient *p=&game.pat[i];if(p->active&&((p->x==x&&p->y==y)||(p->tx==x&&p->ty==y)))return 1;}
 return 0;
}
/* A 2x2 room has two diagonal service stations and two walkable
   interior tiles. The anchor and opposite corner are the stations. */
static int spawn_position(int *sx,int *sy){
 int q[W*H],seen[W*H]={0},head=0,tail=0,start=(H-1)*W;
 if(!floor_tile(0,H-1))return 0;
 q[tail++]=start;seen[start]=1;
 while(head<tail){
  int v=q[head++],x=v%W,y=v/W;
  if(!occupied(x,y,0)){*sx=x;*sy=y;return 1;}
  for(int k=0;k<4;k++){
   int nx=x+map_direction_x(k),ny=y+map_direction_y(k);
   if(nx<0||nx>=W||ny<0||ny>=H||!floor_tile(nx,ny)||!can_cross(x,y,nx,ny))continue;
   int n=ny*W+nx;if(seen[n])continue;
   seen[n]=1;q[tail++]=n;
  }
 }
 return 0;
}
int ticket_next(void){
 if(game.nextTicket<1||game.nextTicket>2000000000u)game.nextTicket=1;
 return (int)game.nextTicket++;
}
/* BFS follows corridors only. A room is a destination, never a shortcut.
   Queue positions must be real free corridor/floor tiles adjacent to the target room;
   patients must never queue on the reception room they are leaving. */
static void queue_room_set(Patient *p,int room){for(int i=0;i<MAX_PAT;i++)if(p==&game.pat[i]){patientQueueRoom[i]=room;return;}}
static int route(Patient *p,int type,int move,int staffAvailable){
 queue_room_set(p,0);
 /* Snapshot reservations for this route only. Rebuild for each patient so
    earlier FIFO moves are visible to the next patient in the same tick. */
 unsigned short occupiedMask[H][W]={0};
 for(int i=0;i<MAX_PAT;i++){
  Patient *other=&game.pat[i];if(!other->active||other==p)continue;
  unsigned short bit=(unsigned short)(1u<<i);
  if(other->x>=0&&other->x<W&&other->y>=0&&other->y<H)occupiedMask[other->y][other->x]|=bit;
  if(other->tx>=0&&other->tx<W&&other->ty>=0&&other->ty<H)occupiedMask[other->ty][other->tx]|=bit;
 }
 int q[W*H],first[W*H],dist[W*H],head=0,tail=0;
 int start=p->y*W+p->x;
 for(int i=0;i<W*H;i++){first[i]=-1;dist[i]=-1;}
 first[start]=start;dist[start]=0;q[tail++]=start;
 int best=-1,bestRoom=-1,bestScore=0x3fffffff,bestQueue=0;
 while(head<tail){
  int v=q[head++],x=v%W,y=v/W;
  for(int k=0;k<4;k++){
   int nx=x+map_direction_x(k),ny=y+map_direction_y(k);if(nx<0||nx>=W||ny<0||ny>=H)continue;
   int n=ny*W+nx;
   if(!can_cross(x,y,nx,ny))continue;
   if(service_type(nx,ny)==type){
    int ax,ay;game_room_anchor(nx,ny,&ax,&ay);
    if(game.broken[ay][ax])continue;
    int roomBusy=occupiedMask[ny][nx]!=0;
    if(!roomBusy&&staffAvailable){
     /* Keep a reachable station reservation stable while walking.
        Other patients see this destination in occupiedMask. */
     int reserved=!p->queue&&p->tx==nx&&p->ty==ny;
     int score=dist[v]*10-(reserved?W*H*10+1:0);
     if(score<bestScore){bestScore=score;best=v;bestRoom=n;bestQueue=0;}
    }else if(floor_tile(x,y)&&!occupiedMask[y][x]){
     /* Any reachable free station takes priority over waiting. */
     int score=W*H*20+1+dist[v]*10;
     if(score<bestScore){bestScore=score;best=v;bestRoom=n;bestQueue=1;}
    }
   }
   if(first[n]>=0||!floor_tile(nx,ny)||occupied(nx,ny,p))continue;
   first[n]=(v==start?n:first[v]);dist[n]=dist[v]+1;q[tail++]=n;
  }
 }
 /* A patient already inside the requested room keeps the room while waiting. */
 if(service_type(p->x,p->y)==type){
  int ax,ay;game_room_anchor(p->x,p->y,&ax,&ay);
  if(!game.broken[ay][ax]&&staffAvailable&&!occupiedMask[p->y][p->x]){
  p->tx=p->x;p->ty=p->y;p->queue=0;return 1;
  }
 }
 /* A failed route must release the old destination. Otherwise a patient
    can indefinitely reserve a station or queue tile they can no longer reach. */
 if(best<0){
  p->tx=p->x;p->ty=p->y;p->queue=1;
  queue_room_set(p,0);
  return 0;
 }
 int tx=best%W,ty=best/W;
 queue_room_set(p,bestQueue?bestRoom+1:0);
 if(!move){p->tx=bestQueue?tx:bestRoom%W;p->ty=bestQueue?ty:bestRoom/W;p->queue=bestQueue;return 1;}
 if(best==start&&!bestQueue){p->x=bestRoom%W;p->y=bestRoom/W;}
 else if(best!=start){int step=first[best];if(step>=0){p->x=step%W;p->y=step/W;}}
 p->tx=bestQueue?tx:bestRoom%W;p->ty=bestQueue?ty:bestRoom/W;p->queue=bestQueue;
 return 1;
}
int game_difficulty(void){
 int level=game.treated/BALANCE_DIFFICULTY_CURES_PER_LEVEL;
 return level>BALANCE_DIFFICULTY_MAX?BALANCE_DIFFICULTY_MAX:level;
}
int game_patient_spawn_interval(void){
 /* Better reputation brings patients in more often; reception upgrades
    also improve the hospital's capacity to attract new arrivals. */
 int interval=BALANCE_ARRIVAL_BASE-(clamp_reputation(game.reputation)*BALANCE_ARRIVAL_REPUTATION_SCALE)/100-game.level[0]-game_difficulty();
 if(interval<BALANCE_ARRIVAL_MIN_INTERVAL)interval=BALANCE_ARRIVAL_MIN_INTERVAL;
 return interval;
}
static int duration(const Patient *p,int roomLevel,int fatigue,int skill){
 int work=game_disease_base_time(p->disease)+(p->severity-1)*2;
 if(fatigue<0)fatigue=0;if(skill<0)skill=0;if(skill>100)skill=100;
 work-=roomLevel+skill/25+((game.researchMask & (1<<6))?2:0);
 if(p->disease==DISEASE_MODERATE&&(game.researchMask&(1<<1)))work-=2;
 if(p->disease==DISEASE_ROUTINE&&(game.researchMask&(1<<2)))work-=2;
 if(game_disease_room(p->disease)==3){if(game.researchMask&(1<<4))work-=2;if(game.researchMask&(1<<5))work-=2;}
 if(game_disease_room(p->disease)==2&&(game.researchMask&(1<<7)))work-=2;
 if(game.researchMask&(1<<8))work-=2;
 work+=fatigue/30;
 return work<2?2:work;
}
static int diagnosis_step_duration(const Patient *p,const StaffMember *worker){
 int work=4+p->severity-game.level[1]-(worker?worker->skill/50:0);
 if(game.researchMask&(1<<0))work--;
 if(game.researchMask&(1<<7))work-=2;
 if(game.researchMask&(1<<8))work--;
 return work<2?2:work;
}
static int treatment_failure_chance(int fatigue,int skill,int confidence,int forced,int roomLevel,int specialty){
 int chance=BALANCE_FAILURE_BASE+fatigue/BALANCE_FAILURE_FATIGUE_DIVISOR-skill/BALANCE_FAILURE_SKILL_DIVISOR+(100-confidence)/BALANCE_FAILURE_CONFIDENCE_DIVISOR;
 chance-=roomLevel*BALANCE_FAILURE_ROOM_REDUCTION;
 if(specialty==1)chance-=BALANCE_FAILURE_SPECIALTY_REDUCTION;
 if(forced)chance+=BALANCE_FAILURE_FORCED_BASE+(100-confidence)/BALANCE_FAILURE_FORCED_CONFIDENCE_DIVISOR;
 if(chance<0)chance=0;if(chance>BALANCE_FAILURE_MAX)chance=BALANCE_FAILURE_MAX;return chance;
 }
int patient_slot(const Patient *p){for(int i=0;i<MAX_PAT;i++)if(p==&game.pat[i])return i;return -1;}
ActionResult game_force_treatment(void){
 Patient *best=NULL;
 for(int i=0;i<MAX_PAT;i++){
  Patient *p=&game.pat[i];
  if(p->active&&p->stage==1&&(!best||p->ticket<best->ticket))best=p;
 }
 if(!best)return ACT_NO_PATIENT;
 staff_release_patient(best);
 best->stage=2;best->wait=0;best->queue=0;best->diagnosisProgress=0;
 best->diagnosisForced=1;best->ticket=ticket_next();
 queue_room_set(best,0);
 audio_play(SFX_FORCE);
 return ACT_OK;
}
void patient_mood(Patient *p){
 if(p->scene>0){p->mood=3;return;}
 if(p->satisfaction>=75)p->mood=1;
 else if(p->satisfaction<25)p->mood=2;
 else p->mood=0;
}
static void cure(Patient *p,const StaffMember *worker,int roomType){
 int skill=worker?worker->skill:50,level=game.level[roomType-1];
 int quality=skill/8+level*7+game_room_comfort()/25-(worker?worker->fatigue/20:0)-(p->severity-1)*2;
 quality+=(game_cleanliness()-70)/BALANCE_CLEANLINESS_QUALITY_DIVISOR;
 p->satisfaction+=quality;
 if(p->satisfaction>100)p->satisfaction=100;
 if(p->satisfaction<0)p->satisfaction=0;
 patient_mood(p);
 int pay=game_disease_reward(p->disease)+(p->severity-1)*25;
 int treatmentCost=game_disease_cost(p->disease)+(p->severity-1)*10;
 pay+=(p->wealth?100:0)+(p->vip?500:0);
 pay=pay*(100+skill/BALANCE_REWARD_SKILL_DIVISOR+level*BALANCE_REWARD_ROOM_BONUS)/100;
 int repGain=1+p->disease+(p->severity/2)+(p->vip?3:0);
 /* Fast, high-quality care earns an additional reputation point. */
 if(p->patience>=75&&p->satisfaction>=75)repGain++;
 if(p->satisfaction>=75){int tip=pay/10;if(tip<5)tip=5;pay+=tip;reputation_change(repGain+2);}
 else if(p->satisfaction<25){reputation_change(-2);game.angry++;}
 else reputation_change(repGain);
 game.money+=pay-treatmentCost;if(game.money<0)game.money=0;
 game.treated++;
 balance_telemetry_cure();
 game.research+=BALANCE_RESEARCH_BASE_POINTS+(p->disease+1)/BALANCE_RESEARCH_DISEASE_DIVISOR;
 p->stage=3;p->wait=0;p->queue=0;
 fx_money(p->x+.5f,p->y+.5f,pay);
 fx_cure(p->x+.5f,p->y+.5f,p->disease);
 audio_play(SFX_CURED);
}
static int roll_disease(void){
 static const int baseWeight[DISEASES]={50,18,12,4,8,8};
 int weight[DISEASES],total=0;
 for(int d=0;d<DISEASES;d++){
  weight[d]=game_disease_unlocked(d)?baseWeight[d]:0;
  if(d>=DISEASE_COMPLEX&&weight[d])weight[d]+=clamp_reputation(game.reputation)/25;
  total+=weight[d];
 }
 if(total<=0)return DISEASE_ROUTINE;
 int roll=(int)(random_next()%(unsigned)total);
 for(int d=0;d<DISEASES;d++){if(roll<weight[d])return d;roll-=weight[d];}
 return DISEASE_ROUTINE;
}
void spawn_patient(int vip,int eventSpawn){
 for(int i=0;i<MAX_PAT;i++)if(!game.pat[i].active){
  Patient p;int sx=0,sy=H-1;
  if(!spawn_position(&sx,&sy))return;
  memset(&p,0,sizeof(p));p.x=sx;p.y=sy;
  p.disease=roll_disease();
  p.severity=game_disease_severity(p.disease)+(int)(random_next()%3u)-1;
  if(p.severity<1)p.severity=1;if(p.severity>5)p.severity=5;
  p.vip=vip;
  p.wealth=vip||(random_next()%100u<(unsigned)(10+clamp_reputation(game.reputation)*40/100));
  p.patience=100;p.satisfaction=70;p.mood=0;p.scene=0;
  p.ticket=ticket_next();p.active=1;
  if(!route(&p,1,0,1))return;
  game.pat[i]=p;route(&game.pat[i],1,0,1);balance_telemetry_arrival();audio_play(SFX_ARRIVE);
  if(p.disease>=DISEASE_COMPLEX&&(random_next()%100u)<45u){game.eventNotice=8+p.disease;game.eventNoticeTime=150;}
  return;
 }
 (void)eventSpawn;
}
/* FIFO is per service stage. A patient already receiving service no
   longer blocks the next ticket. Reservations in tx/ty prevent two
   patients from claiming the same service tile while walking. */

static void patience_tick(Patient *p){
 int drain=game_disease_patience_drain(p->disease);if(drain<1)drain=1;
 /* From level 2, waiting patients lose an extra point every fourth tick;
    at level 3, every third tick. */
 int level=game_difficulty();
 if(level>=2&&p->wait%(level>=3?3:4)==0)drain++;
 if(p->patience>0){p->patience-=drain;if(p->patience<0)p->patience=0;}
 if((p->wait%2)==0&&p->satisfaction>0)p->satisfaction--;
 if(p->x>=0&&p->x<W&&p->y>=0&&p->y<H&&game.dirt[p->y][p->x]>=BALANCE_DIRT_PATIENCE_THRESHOLD&&p->satisfaction>0)p->satisfaction--;
 if(p->patience<=0){
  balance_telemetry_escape();
  staff_release_patient(p);game.angry++;reputation_change(-3);
  if((random_next()%100u)<35u){p->scene=24;p->mood=3;p->stage=4;p->queue=0;audio_play(SFX_LEAVE);}
  else{ghost_from_angry_patient(p);p->active=0;audio_play(SFX_LEAVE);}
 }else patient_mood(p);
}
void patient_arrivals_tick(void){
 if(++game.spawn>=game_patient_spawn_interval()){
  game.spawn=0;
  spawn_patient(0,0);
 }
}
void patient_step(void){
 int order[MAX_PAT],count=0;
 for(int i=0;i<MAX_PAT;i++)if(game.pat[i].active){
  if(game.pat[i].ticket<=0)game.pat[i].ticket=ticket_next();
  int j=count;while(j>0&&game.pat[order[j-1]].ticket>game.pat[i].ticket){order[j]=order[j-1];j--;}
  order[j]=i;count++;
 }
 for(int k=0;k<count;k++){
  Patient *p=&game.pat[order[k]];if(!p->active)continue;
  if(p->stage==4){if(p->scene>0)p->scene--;if(p->scene<=0){ghost_from_angry_patient(p);p->active=0;}continue;}
  if(p->stage==3){if(++p->wait>=24){staff_release_patient(p);p->active=0;audio_play(SFX_LEAVE);}continue;}
  int type=p->stage+1,available=1,slot=order[k];
  if(p->stage==1)available=staff_idle_count(game.doctor_staff)>0||game_patient_treating(slot);
  if(p->stage==2)available=staff_idle_count(game.nurse_staff)>0||game_patient_treating(slot);
  if(!game_patient_treating(slot)&&patient_has_older_waiter(p,type))available=0;
  int ox=p->x,oy=p->y;
  /* Periodic comfort only while inside a service room, not in queues. */
  if((p->stage==1||p->stage==2)&&p->x>=0&&p->x<W&&p->y>=0&&p->y<H&&
     service_type(p->x,p->y)==type&&!p->queue&&game.tick%4==0){
   int comfort=game_room_prestige(p->x,p->y);
   if(comfort>=3&&p->satisfaction<100)p->satisfaction++;
   if(comfort<=1&&p->satisfaction>0)p->satisfaction--;
   patient_mood(p);
  }
  if(!route(p,type,1,available)){p->wait++;patience_tick(p);continue;}
  if(p->x!=p->tx||p->y!=p->ty){p->wait++;patience_tick(p);continue;}
  if(p->queue){p->wait++;patience_tick(p);continue;}
  if(ox!=p->x||oy!=p->y){p->wait=0;continue;}
  if(p->stage==0){
   /* Reception is registration only. Every patient then goes to the Clinic for diagnosis. */
   p->stage=1;p->wait=0;p->ticket=ticket_next();
   p->diagnosisConfidence=0;p->diagnosisSteps=0;p->diagnosisProgress=0;p->diagnosisForced=0;
   continue;
  }
  if(p->stage==1){
   int si=staff_assign(game.doctor_staff,0,p);
   if(si<0){p->wait++;patience_tick(p);continue;}
   StaffMember *worker=&game.doctor_staff[si];
   int target=diagnosis_step_duration(p,worker);
   int gain=10+worker->skill/25+((game.doctor_extra[si].specialty==1)?3:0)+(worker->skill>=75?2:0)+game.level[1]*2+((game.researchMask&(1<<0))?4:0);
   p->diagnosisConfidence+=gain;if(p->diagnosisConfidence>100)p->diagnosisConfidence=100;
   staff_worked(game.doctor_staff,si);
   if(++p->diagnosisProgress>=target){
    if(p->diagnosisSteps<game_disease_diagnosis_steps(p->disease))p->diagnosisSteps++;
    p->diagnosisProgress=0;staff_skill_up(game.doctor_staff,si);
   }
   if(p->diagnosisSteps>=game_disease_diagnosis_steps(p->disease)&&
      p->diagnosisConfidence>=game_disease_diagnosis_threshold(p->disease)){
    /* Research-specialist doctors generate one research point per completed diagnosis. */
    if(game.doctor_extra[si].specialty==2)game.research++;
    staff_release_patient(p);p->stage=2;p->wait=0;p->queue=0;p->ticket=ticket_next();
    audio_play(SFX_DIAG_READY);
   }
  }else if(p->stage==2){
   int roomType=3;
   int si=staff_assign(game.nurse_staff,1,p);
   if(si<0){p->wait++;patience_tick(p);continue;}
   StaffMember *worker=&game.nurse_staff[si];
   int target=duration(p,game.level[roomType-1],worker->fatigue,worker->skill);
   if(worker->skill>=75&&target>2)target--;
   if((game.nurse_extra[si].specialty==1)&&target>2)target--;
   staff_worked(game.nurse_staff,si);
   if(++p->wait>=target){
    if((random_next()%100u)<(unsigned)treatment_failure_chance(worker->fatigue,worker->skill,p->diagnosisConfidence,p->diagnosisForced,game.level[roomType-1],game.nurse_extra[si].specialty)){
     retryTicks[slot]=18;p->wait=0;reputation_change(-1);if(p->satisfaction>8)p->satisfaction-=8;patient_mood(p);
    }else{
     retryTicks[slot]=0;
     staff_skill_up(game.nurse_staff,si);
     staff_release_patient(p);
     cure(p,worker,roomType);
    }
   }
  }
 }
}
