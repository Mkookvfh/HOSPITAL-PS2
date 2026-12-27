#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "fx.h"
#include "audio.h"

Game game;
static int retryTicks[MAX_PAT];
static unsigned int random_next(void);
/* One friendly ghost at a time. */
static int ghostLife,ghostX,ghostY;
static void ghost_from_angry_patient(const Patient *p){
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
int game_patient_retry_ticks(int slot){return slot>=0&&slot<MAX_PAT?retryTicks[slot]:0;}
static int patientQueueRoom[MAX_PAT]; /* transient room grouping for 3D queue labels */
static int doctorPatient[MAX_STAFF]; /* transient staff-to-patient assignments; not part of Save v4 */
static int nursePatient[MAX_STAFF];
int game_queue_room(int slot){return slot>=0&&slot<MAX_PAT?patientQueueRoom[slot]:0;}
int game_queue_count(int roomType){int n=0,stage=roomType-1;for(int i=0;i<MAX_PAT;i++)if(game.pat[i].active&&game.pat[i].queue&&game.pat[i].stage==stage)n++;return n;}
int game_cleanliness(void){int total=0;for(int y=0;y<H;y++)for(int x=0;x<W;x++)total+=game.dirt[y][x];int score=100-total/(W*H);return score<0?0:score;}
int game_patient_happiness(int slot){return slot>=0&&slot<MAX_PAT&&game.pat[slot].active?game.pat[slot].satisfaction:0;}
int game_patient_treating(int slot){
 if(slot<0||slot>=MAX_PAT)return 0;
 for(int i=0;i<MAX_STAFF;i++)if((doctorPatient[i]==slot&&game.doctor_staff[i].active&&game.doctor_staff[i].state==STAFF_TREATING)||(nursePatient[i]==slot&&game.nurse_staff[i].active&&game.nurse_staff[i].state==STAFF_TREATING))return 1;
 return 0;
}
void game_queue_reset(void){
 memset(patientQueueRoom,0,sizeof(patientQueueRoom));
 memset(retryTicks,0,sizeof(retryTicks));
 for(int i=0;i<MAX_STAFF;i++){doctorPatient[i]=-1;nursePatient[i]=-1;game.doctor_extra[i].x=game.doctor_extra[i].y=-1;game.nurse_extra[i].x=game.nurse_extra[i].y=-1;game.doctor_extra[i].restingAtLounge=game.nurse_extra[i].restingAtLounge=0;}
}
/* Disease data schema: id is the stable enum index; diagnosticRooms is a
   bitmask of existing room types required before the illness can appear. */
typedef struct {
 const char *name,*description,*symptom,*treatment,*announcement;
 int room,diagnosticRooms,baseTime,baseCost,cureFee,severity,patienceDrain;
 int contagious,minReputation,minUpgradePoints,diagnosisThreshold,diagnosisSteps;
} DiseaseDef;
static const DiseaseDef diseaseDefs[DISEASES]={
 {"Routine","A suspiciously ordinary case. The patient insists it is probably nothing.",
  "A tiny green check mark and a very serious expression.","Polite Plaster And Tea","ROUTINE CASE AT CURE LAB",
  3,DIAG_RECEPTION,5,25,120,1,1,0,0,0,60,1},
 {"Eyebrow Rebellion","Both eyebrows have started giving separate opinions.",
  "One eyebrow points north while the other points at the snack machine.","Brow Alignment Tuning Fork","EYEBROW REBELLION IN CLINIC",
  3,DIAG_RECEPTION|DIAG_CLINIC,8,45,220,2,1,0,20,1,70,1},
 {"Retro Pixelitis","The patient is slowly rendering in chunky eight-bit squares.",
  "Blocky pixel patches and a flickering outline.","Pixel Recalibration Booth","PIXELITIS NEEDS A WARD",
  3,DIAG_RECEPTION|DIAG_CLINIC|DIAG_WARD,12,100,420,3,2,0,40,2,85,2},
 {"Critical Case","A rare case that has promoted itself to hospital manager.",
  "A flashing red warning symbol above the patient's head.","Emergency Bubble Wrap Stabilizer","CRITICAL CASE ALERT",
  3,DIAG_RECEPTION|DIAG_CLINIC|DIAG_WARD,17,180,760,4,3,1,75,4,95,2},
 {"Bouncy Brain Syndrome","The patient's thoughts arrive before the rest of the head.",
  "A springy head bob and an enthusiastic dancing walk.","Cushion Helmet Spring Reset","BOING BRAIN IN THE CURE LAB",
  3,DIAG_RECEPTION|DIAG_CLINIC,7,40,190,2,1,0,30,1,75,1},
 {"Moonlight Fever","The patient glows softly and believes every lamp is a moon.",
  "A floating lightbulb-like glow above the head.","Moonbeam Rebalancer","MOONLIGHT FEVER IN THE WARD",
  3,DIAG_RECEPTION|DIAG_CLINIC|DIAG_WARD,10,85,360,3,2,0,60,3,90,2}
};
const char *game_disease_name(int d){return d>=0&&d<DISEASES?diseaseDefs[d].name:"Unknown";}
int game_disease_room(int d){return d>=0&&d<DISEASES?diseaseDefs[d].room:2;}
int game_disease_base_time(int d){return d>=0&&d<DISEASES?diseaseDefs[d].baseTime:5;}
int game_disease_reward(int d){return d>=0&&d<DISEASES?diseaseDefs[d].cureFee:100;}
int game_disease_contagious(int d){return d>=0&&d<DISEASES?diseaseDefs[d].contagious:0;}
const char *game_disease_description(int d){return d>=0&&d<DISEASES?diseaseDefs[d].description:"No diagnosis available.";}
const char *game_disease_symptom(int d){return d>=0&&d<DISEASES?diseaseDefs[d].symptom:"Unknown symptom.";}
const char *game_disease_treatment(int d){return d>=0&&d<DISEASES?diseaseDefs[d].treatment:"General treatment";}
const char *game_disease_announcement(int d){return d>=0&&d<DISEASES?diseaseDefs[d].announcement:"PATIENT ARRIVED";}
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
 if(game.reputation<def->minReputation&&upgrades<def->minUpgradePoints)return 0;
 if((def->diagnosticRooms&DIAG_RECEPTION)&&game_room_count(1)<1)return 0;
 if((def->diagnosticRooms&DIAG_CLINIC)&&game_room_count(2)<1)return 0;
 if((def->diagnosticRooms&DIAG_WARD)&&game_room_count(3)<1)return 0;
 return 1;
}
const char *game_patient_bark(int slot){
 if(slot<0||slot>=MAX_PAT||!game.pat[slot].active)return "";
 const Patient *p=&game.pat[slot];
 if(p->mood==3)return "MAD";
 if(p->mood==2)return "HELP";
 if(p->wait>18)return "WAIT";
 switch(p->disease){case DISEASE_MODERATE:return "HUH";case DISEASE_COMPLEX:return "PIXEL";case DISEASE_CRITICAL:return "ALERT";case DISEASE_BOUNCY:return "BOING";case DISEASE_WARD_ONLY:return "GLOW";default:return "OK";}
}
const int build_cost[7]={100,250,350,25,40,55,65};
static const int dx[4]={1,-1,0,0},dy[4]={0,0,1,-1};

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
static int service_type(int x,int y){
 int ax,ay,t=game_room_anchor(x,y,&ax,&ay);
 if(!t)return 0;
 if(game_layout_big(x,y))return game.furniture[y][x]==1?t:0;
 return x==ax&&y==ay?t:0;
}
static int floor_tile(int x,int y){
 int t=game.tile[y][x];
 return t==0||t==4||(game_layout_big(x,y)&&game.furniture[y][x]==0);
}
static int can_cross(int x,int y,int nx,int ny){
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
static int spawn_position(int *sx,int *sy){
 int q[W*H],seen[W*H]={0},head=0,tail=0,start=(H-1)*W;
 if(!floor_tile(0,H-1))return 0;
 q[tail++]=start;seen[start]=1;
 while(head<tail){
  int v=q[head++],x=v%W,y=v/W;
  if(!occupied(x,y,0)){*sx=x;*sy=y;return 1;}
  for(int k=0;k<4;k++){
   int nx=x+dx[k],ny=y+dy[k];
   if(nx<0||nx>=W||ny<0||ny>=H||!floor_tile(nx,ny)||!can_cross(x,y,nx,ny))continue;
   int n=ny*W+nx;if(seen[n])continue;
   seen[n]=1;q[tail++]=n;
  }
 }
 return 0;
}
static int ticket_next(void){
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
   int nx=x+dx[k],ny=y+dy[k];if(nx<0||nx>=W||ny<0||ny>=H)continue;
   int n=ny*W+nx;
   if(!can_cross(x,y,nx,ny))continue;
   if(service_type(nx,ny)==type){
    int ax,ay;game_room_anchor(nx,ny,&ax,&ay);
    if(game.broken[ay][ax])continue;
    int roomBusy=occupiedMask[ny][nx]!=0;
    if(!roomBusy&&staffAvailable){
     int score=dist[v]*10;
     if(score<bestScore){bestScore=score;best=v;bestRoom=n;bestQueue=0;}
    }else if(floor_tile(x,y)&&!occupiedMask[y][x]){
     int score=1000+dist[v]*10;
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
  if(!game.broken[ay][ax]){
  p->tx=p->x;p->ty=p->y;p->queue=0;return 1;
  }
 }
 if(best<0)return 0;
 int tx=best%W,ty=best/W;
 queue_room_set(p,bestQueue?bestRoom+1:0);
 if(!move){p->tx=bestQueue?tx:bestRoom%W;p->ty=bestQueue?ty:bestRoom/W;p->queue=bestQueue;return 1;}
 if(best==start&&!bestQueue){p->x=bestRoom%W;p->y=bestRoom/W;}
 else if(best!=start){int step=first[best];if(step>=0){p->x=step%W;p->y=step/W;}}
 p->tx=bestQueue?tx:bestRoom%W;p->ty=bestQueue?ty:bestRoom/W;p->queue=bestQueue;
 return 1;
}
static int clamp_reputation(int value){
 if(value<0)return 0;
 if(value>100)return 100;
 return value;
}
static void reputation_change(int amount){
 game.reputation=clamp_reputation(game.reputation+amount);
}
int game_patient_spawn_interval(void){
 /* Better reputation brings patients in more often; reception upgrades
    also improve the hospital's capacity to attract new arrivals. */
 int interval=10-(clamp_reputation(game.reputation)*5)/100-game.level[0];
 if(interval<4)interval=4;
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
static int treatment_failure_chance(int fatigue,int skill,int confidence,int forced,int roomLevel){
 int chance=2+fatigue/18-skill/20+(100-confidence)/12;
 chance-=roomLevel*3;
 if(forced)chance+=10+(100-confidence)/5;
 if(chance<0)chance=0;if(chance>35)chance=35;return chance;
}
static void staff_skill_up(StaffMember *staff,int index){
 if(index>=0&&staff[index].skill<100)staff[index].skill++;
}
const char *game_specialty_name(int nurse,int specialty){
 static const char *names[2][SPECIALTIES]={{"GENERAL","DIAGNOSIS","RESEARCH"},{"GENERAL","WARD","SUPPORT"}};
 return names[!!nurse][specialty>=0&&specialty<SPECIALTIES?specialty:0];
}
static StaffExtra *staff_extra(int nurse){return nurse?game.nurse_extra:game.doctor_extra;}
static int lounge_reserved(int x,int y,int nurse,int index){
 for(int n=0;n<2;n++){
  StaffMember *s=n?game.nurse_staff:game.doctor_staff;
  StaffExtra *e=staff_extra(n);
  for(int i=0;i<MAX_STAFF;i++)if((n!=nurse||i!=index)&&s[i].active&&s[i].state==STAFF_RESTING&&e[i].x==x&&e[i].y==y)return 1;
 }
 return 0;
}
/* Walk one grid step toward the nearest reachable free lounge tile. */
static int lounge_step(StaffExtra *e,int nurse,int index){
 if(e->x<0||e->x>=W||e->y<0||e->y>=H){e->x=0;e->y=H-1;}
 int start=e->y*W+e->x,q[W*H],first[W*H],head=0,tail=0;
 for(int i=0;i<W*H;i++)first[i]=-1;
 first[start]=start;q[tail++]=start;
 while(head<tail){
  int v=q[head++],x=v%W,y=v/W;
  if(game.tile[y][x]==4&&!lounge_reserved(x,y,nurse,index)){
   if(v==start){e->restingAtLounge=1;return 1;}
   int step=first[v];e->x=step%W;e->y=step/W;
   e->restingAtLounge=(step==v);return e->restingAtLounge;
  }
  for(int k=0;k<4;k++){
   int nx=x+dx[k],ny=y+dy[k];
   if(nx<0||nx>=W||ny<0||ny>=H||!floor_tile(nx,ny))continue;
   int n=ny*W+nx;
   if(first[n]>=0||lounge_reserved(nx,ny,nurse,index))continue;
   first[n]=v==start?n:first[v];q[tail++]=n;
  }
 }
 e->restingAtLounge=0;return -1;
}
static void staff_begin_tick(StaffMember *staff,int nurse){
 int *assignment=nurse?nursePatient:doctorPatient;
 StaffExtra *extra=staff_extra(nurse);
 for(int i=0;i<MAX_STAFF;i++)if(staff[i].active){
  if(staff[i].state==STAFF_TREATING){
   int slot=assignment[i];
   int expectedStage=nurse?2:1;
   if(slot<0||slot>=MAX_PAT||!game.pat[slot].active||game.pat[slot].stage!=expectedStage){
    assignment[i]=-1;staff[i].state=staff[i].fatigue>=90?STAFF_RESTING:STAFF_IDLE;
   }
  }
  if(staff[i].state==STAFF_TRAINING){if(staff[i].training>0)staff[i].training--;if(staff[i].training<=0){staff[i].skill+=((game.researchMask&(1<<11))?15:((game.researchMask&(1<<9))?10:5));if(staff[i].skill>100)staff[i].skill=100;staff[i].state=STAFF_IDLE;staff[i].happiness+=3;if(staff[i].happiness>100)staff[i].happiness=100;}}
  else if(staff[i].state==STAFF_RESTING){
   int arrived=lounge_step(&extra[i],nurse,i);
   int recovery=arrived==1?5:(arrived<0?1:0);
   if(arrived==1){int bonus=game_room_prestige(extra[i].x,extra[i].y)/2;
   staff[i].fatigue-=bonus;if(staff[i].fatigue<0)staff[i].fatigue=0;
   staff[i].happiness+=2+bonus;if(staff[i].happiness>100)staff[i].happiness=100;}
   else if(arrived<0&&game.tick%8==0&&staff[i].happiness>0)staff[i].happiness--;
   staff[i].fatigue-=recovery;if(staff[i].fatigue<0)staff[i].fatigue=0;
   if(staff[i].fatigue<=30){staff[i].state=STAFF_IDLE;extra[i].restingAtLounge=0;}
  }
  else if(staff[i].state==STAFF_IDLE){if(staff[i].fatigue>0){staff[i].fatigue--;if(nurse&&extra[i].specialty==2&&staff[i].fatigue>0)staff[i].fatigue--;}if(game.tick%10==0&&staff[i].happiness<100)staff[i].happiness++;}
 }
}
static int staff_idle_count(const StaffMember *staff){int n=0;for(int i=0;i<MAX_STAFF;i++)if(staff[i].active&&staff[i].state==STAFF_IDLE)n++;return n;}
static int patient_slot(const Patient *p){for(int i=0;i<MAX_PAT;i++)if(p==&game.pat[i])return i;return -1;}
static void staff_release_patient(const Patient *p){
 int slot=patient_slot(p);if(slot<0)return;
 for(int i=0;i<MAX_STAFF;i++){
  if(doctorPatient[i]==slot){doctorPatient[i]=-1;if(game.doctor_staff[i].state==STAFF_TREATING)game.doctor_staff[i].state=game.doctor_staff[i].fatigue>=90?STAFF_RESTING:STAFF_IDLE;}
  if(nursePatient[i]==slot){nursePatient[i]=-1;if(game.nurse_staff[i].state==STAFF_TREATING)game.nurse_staff[i].state=game.nurse_staff[i].fatigue>=90?STAFF_RESTING:STAFF_IDLE;}
 }
}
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
static int staff_assign(StaffMember *staff,int nurse,Patient *p){
 int slot=patient_slot(p);if(slot<0)return -1;
 int *assignment=nurse?nursePatient:doctorPatient;
 for(int i=0;i<MAX_STAFF;i++)if(staff[i].active&&staff[i].state==STAFF_TREATING&&assignment[i]==slot)return i;
 int best=-1,bestScore=-1000;
 /* Doctors specialize in diagnosis, nurses in treatment; prefer qualified, rested staff. */
 for(int i=0;i<MAX_STAFF;i++)if(staff[i].active&&staff[i].state==STAFF_IDLE){
  int spec=staff_extra(nurse)[i].specialty;
  int match=(spec==1); /* diagnosis for doctors, ward for nurses */
  int score=staff[i].skill-staff[i].fatigue*2+(match?25:0);
  if(score>bestScore){best=i;bestScore=score;}
 }
 if(best>=0){staff[best].state=STAFF_TREATING;assignment[best]=slot;StaffExtra *e=staff_extra(nurse);e[best].x=p->x;e[best].y=p->y;e[best].restingAtLounge=0;}
 return best;
}
static void staff_worked(StaffMember *staff,int index){if(index>=0){staff[index].fatigue+=(game.researchMask&(1<<10))?1:2;if(staff[index].fatigue>100)staff[index].fatigue=100;if(game.tick%10==0&&staff[index].happiness>0)staff[index].happiness--;}}
int game_average_fatigue(int nurse){
 StaffMember *staff=nurse?game.nurse_staff:game.doctor_staff;int total=0,count=0;
 for(int i=0;i<MAX_STAFF;i++)if(staff[i].active){total+=staff[i].fatigue;count++;}
 return count?(total+count/2)/count:0;
}
int game_average_skill(int nurse){
 StaffMember *staff=nurse?game.nurse_staff:game.doctor_staff;int total=0,count=0;
 for(int i=0;i<MAX_STAFF;i++)if(staff[i].active){total+=staff[i].skill;count++;}
 return count?(total+count/2)/count:0;
}
int game_average_happiness(int nurse){StaffMember *s=nurse?game.nurse_staff:game.doctor_staff;int t=0,n=0;for(int i=0;i<MAX_STAFF;i++)if(s[i].active){t+=s[i].happiness;n++;}return n?(t+n/2)/n:0;}
int game_period_funding(void){return 20+clamp_reputation(game.reputation)/2;}
int game_total_salary(void){int t=game.janitors*50;for(int i=0;i<MAX_STAFF;i++){if(game.doctor_staff[i].active)t+=game.doctor_staff[i].salary;if(game.nurse_staff[i].active)t+=game.nurse_staff[i].salary;}return t;}
int game_janitor_hire(void){if(game.janitors>=MAX_JANITORS)return ACT_MAX;if(game.money<250)return ACT_NO_MONEY;for(int i=0;i<MAX_JANITORS;i++)if(!game.janitor[i].active){game.janitor[i].active=1;game.janitor[i].x=0;game.janitor[i].y=H-1;game.janitor[i].fatigue=0;game.janitors++;game.money-=250;audio_play(SFX_HIRE);return ACT_OK;}return ACT_MAX;}
const char *game_staff_action(int s){switch(s){case STAFF_TREATING:return "TREAT";case STAFF_RESTING:return "REST";case STAFF_TRAINING:return "TRAIN";default:return "IDLE";}}
ActionResult game_staff_train(int nurse,int specialty){StaffMember *s=nurse?game.nurse_staff:game.doctor_staff;int cost=nurse?200:250,best=-1;if(specialty<0||specialty>=SPECIALTIES)return ACT_BLOCKED;if(game.money<cost)return ACT_NO_MONEY;for(int i=0;i<MAX_STAFF;i++)if(s[i].active&&s[i].state==STAFF_IDLE&&(best<0||s[i].skill<s[best].skill))best=i;if(best<0)return ACT_BLOCKED;if(s[best].skill>=100)return ACT_MAX;game.money-=cost;staff_extra(nurse)[best].specialty=specialty;s[best].state=STAFF_TRAINING;s[best].training=30;return ACT_OK;}
static void patient_mood(Patient *p){
 if(p->scene>0){p->mood=3;return;}
 if(p->satisfaction>=75)p->mood=1;
 else if(p->satisfaction<25)p->mood=2;
 else p->mood=0;
}
static void cure(Patient *p,const StaffMember *worker,int roomType){
 int skill=worker?worker->skill:50,level=game.level[roomType-1];
 int quality=skill/8+level*7+game_room_comfort()/25-(worker?worker->fatigue/20:0)-(p->severity-1)*2;
 quality+=(game_cleanliness()-70)/10;
 p->satisfaction+=quality;
 if(p->satisfaction>100)p->satisfaction=100;
 if(p->satisfaction<0)p->satisfaction=0;
 patient_mood(p);
 int pay=game_disease_reward(p->disease)+(p->severity-1)*25;
 int treatmentCost=game_disease_cost(p->disease)+(p->severity-1)*10;
 pay+=(p->wealth?100:0)+(p->vip?500:0);
 pay=pay*(100+skill/4+level*12)/100;
 int repGain=1+p->disease+(p->severity/2)+(p->vip?3:0);
 /* Fast, high-quality care earns an additional reputation point. */
 if(p->patience>=75&&p->satisfaction>=75)repGain++;
 if(p->satisfaction>=75){int tip=pay/10;if(tip<5)tip=5;pay+=tip;reputation_change(repGain+2);}
 else if(p->satisfaction<25){reputation_change(-2);game.angry++;}
 else reputation_change(repGain);
 game.money+=pay-treatmentCost;if(game.money<0)game.money=0;
 game.treated++;
 game.research+=1+p->disease;
 p->stage=3;p->wait=0;p->queue=0;
 fx_money(p->x+.5f,p->y+.5f,pay);
 fx_cure(p->x+.5f,p->y+.5f,p->disease);
 audio_play(SFX_CURED);
}
static unsigned int random_next(void){
 game.eventSeed=game.eventSeed*1664525u+1013904223u;
 return game.eventSeed>>8;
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
static void spawn_patient(int vip,int eventSpawn){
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
  game.pat[i]=p;route(&game.pat[i],1,0,1);audio_play(SFX_ARRIVE);
  if(p.disease>=DISEASE_COMPLEX&&(random_next()%100u)<45u){game.eventNotice=8+p.disease;game.eventNoticeTime=150;}
  return;
 }
 (void)eventSpawn;
}
static void events(void){
 if(game.eventNoticeTime>0)game.eventNoticeTime--;
 if(game.outage>0){if(--game.outage==0){game.eventNotice=6;game.eventNoticeTime=150;audio_play(SFX_POWER_ON);}return;}
 if(game.eventWait>0&&--game.eventWait>0)return;
 game.eventWait=150+(int)(random_next()%151u);
 switch(random_next()%5u){
 case 0: game.outage=40+(int)(random_next()%21u);game.eventNotice=1;game.eventNoticeTime=150;audio_play(SFX_POWER_OUT);break;
 case 1:{
  int count=3+(int)(random_next()%3u),added=0;
  for(int n=0;n<count;n++){int before=game_active_patients();spawn_patient(0,1);if(game_active_patients()>before)added++;}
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
static int older_waiting(const Patient *p,int roomType){
 /* Patients already receiving service do not block the next free station. */
 for(int i=0;i<MAX_PAT;i++){const Patient *q=&game.pat[i];
  if(q==p||!q->active||q->stage!=p->stage||q->ticket<=0||q->ticket>=p->ticket||game_patient_treating(i))continue;
  int queued=game_queue_room(i);
  if(queued>0&&queued<=W*H&&service_type((queued-1)%W,(queued-1)/W)==roomType)return 1;
  if(q->tx>=0&&q->tx<W&&q->ty>=0&&q->ty<H&&service_type(q->tx,q->ty)==roomType)return 1;
 }
 return 0;
}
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
static void patience_tick(Patient *p){
 int drain=game_disease_patience_drain(p->disease);if(drain<1)drain=1;
 if(p->patience>0){p->patience-=drain;if(p->patience<0)p->patience=0;}
 if((p->wait%2)==0&&p->satisfaction>0)p->satisfaction--;
 if(p->x>=0&&p->x<W&&p->y>=0&&p->y<H&&game.dirt[p->y][p->x]>=35&&p->satisfaction>0)p->satisfaction--;
 if(p->patience<=0){
  staff_release_patient(p);game.angry++;reputation_change(-3);
  if((random_next()%100u)<35u){p->scene=24;p->mood=3;p->stage=4;p->queue=0;audio_play(SFX_LEAVE);}
  else{ghost_from_angry_patient(p);p->active=0;audio_play(SFX_LEAVE);}
 }else patient_mood(p);
}
void game_step(void){
 for(int i=0;i<MAX_PAT;i++)if(retryTicks[i]>0)retryTicks[i]--;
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
 if(game.researchTime>0&&--game.researchTime==0){if(game.researchProject>=0&&game.researchProject<TECH_COUNT){game.researchMask|=1<<game.researchProject;game.tech++;}game.researchProject=-1;audio_play(SFX_UPGRADE);}
 staff_begin_tick(game.doctor_staff,0);staff_begin_tick(game.nurse_staff,1);
 if(game.tick%4==0)for(int i=0;i<MAX_PAT;i++)if(game.pat[i].active){int x=game.pat[i].x,y=game.pat[i].y;if(x>=0&&x<W&&y>=0&&y<H&&floor_tile(x,y)&&game.dirt[y][x]<100)game.dirt[y][x]++;}
 janitor_step();
 if(game.tick>0&&game.tick%60==0){
  int wages=game_total_salary(),funding=game_period_funding();
  game.money+=funding;
  if(game.money>=wages){game.money-=wages;game.eventNotice=14;}
  else{
   game.money=0;game.eventNotice=15;
   for(int i=0;i<MAX_STAFF;i++){
    if(game.doctor_staff[i].active){game.doctor_staff[i].happiness-=2;if(game.doctor_staff[i].happiness<0)game.doctor_staff[i].happiness=0;}
    if(game.nurse_staff[i].active){game.nurse_staff[i].happiness-=2;if(game.nurse_staff[i].happiness<0)game.nurse_staff[i].happiness=0;}
   }
   reputation_change(-1);
  }
  game.eventNoticeTime=150;
 }
 if(++game.spawn>=game_patient_spawn_interval()){
  game.spawn=0;
  spawn_patient(0,0);
 }
 events();
 if(game.outage>0)return;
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
  if(!game_patient_treating(slot)&&older_waiting(p,type))available=0;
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
    if((random_next()%100u)<(unsigned)treatment_failure_chance(worker->fatigue,worker->skill,p->diagnosisConfidence,p->diagnosisForced,game.level[roomType-1])){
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
static int patient_on(int x,int y){return game_patient_uses(x,y);}
ActionResult game_hire(int nurse){
 int *count=nurse?&game.nurses:&game.doctors,price=nurse?150:200;StaffMember *staff=nurse?game.nurse_staff:game.doctor_staff;
 if(*count>=MAX_STAFF)return ACT_MAX;
 if(game.money<price)return ACT_NO_MONEY;
 for(int i=0;i<MAX_STAFF;i++)if(!staff[i].active){staff[i].active=1;staff[i].fatigue=0;staff[i].state=STAFF_IDLE;staff[i].skill=50;staff[i].salary=nurse?60:80;staff[i].happiness=100;staff[i].training=0;memset(&staff_extra(nurse)[i],0,sizeof(StaffExtra));staff_extra(nurse)[i].x=staff_extra(nurse)[i].y=-1;break;}
 game.money-=price;(*count)++;audio_play(SFX_HIRE);return ACT_OK;
}
ActionResult game_fire(int nurse){
 int *count=nurse?&game.nurses:&game.doctors,refund=nurse?75:100;StaffMember *staff=nurse?game.nurse_staff:game.doctor_staff;
 if(*count<=0)return ACT_MAX;
 for(int i=MAX_STAFF-1;i>=0;i--)if(staff[i].active){
  int *assignment=nurse?nursePatient:doctorPatient;
  if(assignment[i]>=0&&assignment[i]<MAX_PAT){Patient *p=&game.pat[assignment[i]];if(p->active){p->wait=0;}}
  assignment[i]=-1;
  memset(&staff[i],0,sizeof(staff[i]));memset(&staff_extra(nurse)[i],0,sizeof(StaffExtra));(*count)--;game.money+=refund;audio_play(SFX_SELL);return ACT_OK;}
 *count=0;return ACT_MAX;
}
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
int game_repair(void){
 int x=game.px,y=game.py;
 if(!game.broken[y][x])return 0;
 if(game.money<100)return -1;
 game.money-=100;game.broken[y][x]=0;audio_play(SFX_REPAIR);return 1;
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

/* Validate a proposed 2x2 layout. Every empty tile must connect to the
   doorway; each service station needs an adjacent walkable approach. */
static int layout_valid(int ax,int ay){
 int dx4[4]={0,1,0,-1},dy4[4]={-1,0,1,0};
 int doorX=-1,doorY=-1,doors=0,empty=0,services=0;
 for(int y=ay;y<ay+2;y++)for(int x=ax;x<ax+2;x++){
  int d=game.door[y][x],f=game.furniture[y][x];
  if(!f)empty++;if(f==1)services++;
  if(d){int nx=x+dx4[d-1],ny=y+dy4[d-1];
   if(f||nx<0||nx>=W||ny<0||ny>=H||game_room_anchor(nx,ny,0,0)||!floor_tile(nx,ny))return 0;
   doorX=x;doorY=y;doors++;
  }
 }
 if(doors!=1||services<1||services>2)return 0;
 int seen[2][2]={{0}},qx[4],qy[4],head=0,tail=0;
 qx[tail]=doorX;qy[tail++]=doorY;seen[doorY-ay][doorX-ax]=1;
 while(head<tail){int x=qx[head],y=qy[head++];
  for(int k=0;k<4;k++){int nx=x+dx4[k],ny=y+dy4[k];
   if(nx<ax||nx>=ax+2||ny<ay||ny>=ay+2||seen[ny-ay][nx-ax]||game.furniture[ny][nx])continue;
   seen[ny-ay][nx-ax]=1;qx[tail]=nx;qy[tail++]=ny;
  }
 }
 if(tail!=empty)return 0;
 for(int y=ay;y<ay+2;y++)for(int x=ax;x<ax+2;x++)if(game.furniture[y][x]==1){
  int ok=0;for(int k=0;k<4;k++){int nx=x+dx4[k],ny=y+dy4[k];
   if(nx>=ax&&nx<ax+2&&ny>=ay&&ny<ay+2&&seen[ny-ay][nx-ax])ok=1;}
  if(!ok)return 0;
 }
 return 1;
}
/* tool: 0 remove, 1 service station, 2 plant, 3 bench, 4 lamp, 5 door.
   Rotation is clockwise: north, east, south, west. */
ActionResult game_layout_edit(int tool,int rot){
 int x=game.px,y=game.py,ax,ay,t=game_room_anchor(x,y,&ax,&ay);
 if(!game_layout_big(x,y)||tool<0||tool>5||rot<0||rot>3)return ACT_BLOCKED;
 for(int yy=ay;yy<ay+2;yy++)for(int xx=ax;xx<ax+2;xx++)if(game_patient_uses(xx,yy))return ACT_PATIENT_HERE;
 unsigned char f[2][2],r[2][2],d[2][2];
 for(int j=0;j<2;j++)for(int k=0;k<2;k++){f[j][k]=game.furniture[ay+j][ax+k];r[j][k]=game.rotation[ay+j][ax+k];d[j][k]=game.door[ay+j][ax+k];}
 if(tool==5){
  for(int j=0;j<2;j++)for(int k=0;k<2;k++)game.door[ay+j][ax+k]=0;
  game.door[y][x]=rot+1;
 }else{game.furniture[y][x]=tool;game.rotation[y][x]=rot;}
 if(!layout_valid(ax,ay)){
  for(int j=0;j<2;j++)for(int k=0;k<2;k++){game.furniture[ay+j][ax+k]=f[j][k];game.rotation[ay+j][ax+k]=r[j][k];game.door[ay+j][ax+k]=d[j][k];}
  return ACT_BLOCKED;
 }
 audio_play(SFX_BUILD);return ACT_OK;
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
ActionResult game_hire(int nurse){
 int *count=nurse?&game.nurses:&game.doctors,price=nurse?150:200;StaffMember *staff=nurse?game.nurse_staff:game.doctor_staff;
 if(*count>=MAX_STAFF)return ACT_MAX;
 if(game.money<price)return ACT_NO_MONEY;
 for(int i=0;i<MAX_STAFF;i++)if(!staff[i].active){staff[i].active=1;staff[i].fatigue=0;staff[i].state=STAFF_IDLE;staff[i].skill=50;staff[i].salary=nurse?60:80;staff[i].happiness=100;staff[i].training=0;memset(&staff_extra(nurse)[i],0,sizeof(StaffExtra));staff_extra(nurse)[i].x=staff_extra(nurse)[i].y=-1;break;}
 game.money-=price;(*count)++;audio_play(SFX_HIRE);return ACT_OK;
}
ActionResult game_fire(int nurse){
 int *count=nurse?&game.nurses:&game.doctors,refund=nurse?75:100;StaffMember *staff=nurse?game.nurse_staff:game.doctor_staff;
 if(*count<=0)return ACT_MAX;
 for(int i=MAX_STAFF-1;i>=0;i--)if(staff[i].active){
  int *assignment=nurse?nursePatient:doctorPatient;
  if(assignment[i]>=0&&assignment[i]<MAX_PAT){Patient *p=&game.pat[assignment[i]];if(p->active){p->wait=0;}}
  assignment[i]=-1;
  memset(&staff[i],0,sizeof(staff[i]));memset(&staff_extra(nurse)[i],0,sizeof(StaffExtra));(*count)--;game.money+=refund;audio_play(SFX_SELL);return ACT_OK;}
 *count=0;return ACT_MAX;
}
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
int game_repair(void){
 int x=game.px,y=game.py;
 if(!game.broken[y][x])return 0;
 if(game.money<100)return -1;
 game.money-=100;game.broken[y][x]=0;audio_play(SFX_REPAIR);return 1;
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
