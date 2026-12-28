#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "patient.h"
#include "construction.h"
#include "staff.h"
#include "events.h"
#include "economy.h"
#include "fx.h"
#include "audio.h"
#include "balance.h"
static int doctorPatient[MAX_STAFF]; /* transient staff-to-patient assignments; not part of Save v4 */
static int nursePatient[MAX_STAFF];
int game_patient_treating(int slot){
 if(slot<0||slot>=MAX_PAT)return 0;
 for(int i=0;i<MAX_STAFF;i++)if((doctorPatient[i]==slot&&game.doctor_staff[i].active&&game.doctor_staff[i].state==STAFF_TREATING)||(nursePatient[i]==slot&&game.nurse_staff[i].active&&game.nurse_staff[i].state==STAFF_TREATING))return 1;
 return 0;
}
int game_patient_staff(int slot,int *nurse){
 if(slot<0||slot>=MAX_PAT||!game.pat[slot].active)return -1;
 for(int i=0;i<MAX_STAFF;i++){
  if(doctorPatient[i]==slot&&game.doctor_staff[i].active&&game.doctor_staff[i].state==STAFF_TREATING){*nurse=0;return i;}
  if(nursePatient[i]==slot&&game.nurse_staff[i].active&&game.nurse_staff[i].state==STAFF_TREATING){*nurse=1;return i;}
 }
 return -1;
}
void staff_queue_reset(void){
 for(int i=0;i<MAX_STAFF;i++){doctorPatient[i]=-1;nursePatient[i]=-1;game.doctor_extra[i].x=game.doctor_extra[i].y=-1;game.nurse_extra[i].x=game.nurse_extra[i].y=-1;game.doctor_extra[i].restingAtLounge=game.nurse_extra[i].restingAtLounge=0;}
}
void staff_skill_up(StaffMember *staff,int index){
 if(index>=0&&staff[index].skill<100)staff[index].skill++;
}
const char *game_specialty_name(int nurse,int specialty){
 static const char *names[2][SPECIALTIES]={{"ทั่วไป","วินิจฉัย","วิจัย"},{"ทั่วไป","ห้องรักษา","สนับสนุน"}};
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
   int nx=x+map_direction_x(k),ny=y+map_direction_y(k);
   if(nx<0||nx>=W||ny<0||ny>=H||!floor_tile(nx,ny)||!can_cross(x,y,nx,ny))continue;
   int n=ny*W+nx;
   if(first[n]>=0||lounge_reserved(nx,ny,nurse,index))continue;
   first[n]=v==start?n:first[v];q[tail++]=n;
  }
 }
 e->restingAtLounge=0;return -1;
}
void staff_begin_tick(StaffMember *staff,int nurse){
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
  if(staff[i].state==STAFF_TRAINING){if(staff[i].training>0)staff[i].training--;if(staff[i].training<=0){staff[i].skill+=((game.researchMask&(1<<11))?15:((game.researchMask&(1<<9))?10:BALANCE_TRAINING_BASE_SKILL));if(staff[i].skill>100)staff[i].skill=100;staff[i].state=STAFF_IDLE;staff[i].happiness+=3;if(staff[i].happiness>100)staff[i].happiness=100;}}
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
  else if(staff[i].state==STAFF_IDLE && staff[i].fatigue>=90){staff[i].state=STAFF_RESTING;extra[i].restingAtLounge=0;}
  else if(staff[i].state==STAFF_IDLE){if(staff[i].fatigue>0){staff[i].fatigue--;if(nurse&&extra[i].specialty==2&&staff[i].fatigue>0)staff[i].fatigue--;}if(game.tick%10==0&&staff[i].happiness<100)staff[i].happiness++;}
 }
}
int staff_idle_count(const StaffMember *staff){int n=0;for(int i=0;i<MAX_STAFF;i++)if(staff[i].active&&staff[i].state==STAFF_IDLE)n++;return n;}
void staff_release_patient(const Patient *p){
 int slot=patient_slot(p);if(slot<0)return;
 for(int i=0;i<MAX_STAFF;i++){
  if(doctorPatient[i]==slot){doctorPatient[i]=-1;if(game.doctor_staff[i].state==STAFF_TREATING)game.doctor_staff[i].state=game.doctor_staff[i].fatigue>=90?STAFF_RESTING:STAFF_IDLE;}
  if(nursePatient[i]==slot){nursePatient[i]=-1;if(game.nurse_staff[i].state==STAFF_TREATING)game.nurse_staff[i].state=game.nurse_staff[i].fatigue>=90?STAFF_RESTING:STAFF_IDLE;}
 }
}
int staff_assign(StaffMember *staff,int nurse,Patient *p){
 int slot=patient_slot(p);if(slot<0)return -1;
 int *assignment=nurse?nursePatient:doctorPatient;
 for(int i=0;i<MAX_STAFF;i++)if(staff[i].active&&staff[i].state==STAFF_TREATING&&assignment[i]==slot)return i;
 int best=-1,bestScore=-1000;
 /* Doctors specialize in diagnosis, nurses in treatment; prefer qualified, rested staff. */
 for(int i=0;i<MAX_STAFF;i++)if(staff[i].active&&staff[i].state==STAFF_IDLE){
  int spec=staff_extra(nurse)[i].specialty;
  int match=(spec==1); /* diagnosis for doctors, ward for nurses */
  int score=staff[i].skill-staff[i].fatigue*2+staff[i].happiness/BALANCE_STAFF_HAPPINESS_SCORE_DIVISOR+(match?25:0);
  if(score>bestScore){best=i;bestScore=score;}
 }
 if(best>=0){staff[best].state=STAFF_TREATING;assignment[best]=slot;StaffExtra *e=staff_extra(nurse);e[best].x=p->x;e[best].y=p->y;e[best].restingAtLounge=0;}
 return best;
}
void staff_worked(StaffMember *staff,int index){if(index>=0){staff[index].fatigue+=(game.researchMask&(1<<10))?1:2;if(staff[index].fatigue>100)staff[index].fatigue=100;if(game.tick%10==0&&staff[index].happiness>0)staff[index].happiness--;}}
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
int game_total_salary(void){int t=game.janitors*50;for(int i=0;i<MAX_STAFF;i++){if(game.doctor_staff[i].active)t+=game.doctor_staff[i].salary;if(game.nurse_staff[i].active)t+=game.nurse_staff[i].salary;}return t;}
int game_janitor_hire(void){if(game.janitors>=MAX_JANITORS)return ACT_MAX;if(game.money<250)return ACT_NO_MONEY;for(int i=0;i<MAX_JANITORS;i++)if(!game.janitor[i].active){game.janitor[i].active=1;game.janitor[i].x=0;game.janitor[i].y=H-1;game.janitor[i].fatigue=0;game.janitors++;game.money-=250;audio_play(SFX_HIRE);return ACT_OK;}return ACT_MAX;}
const char *game_staff_action(int s){switch(s){case STAFF_TREATING:return "กำลังรักษา";case STAFF_RESTING:return "กำลังพัก";case STAFF_TRAINING:return "กำลังฝึก";default:return "ว่าง";}}
ActionResult game_staff_train(int nurse,int specialty){StaffMember *s=nurse?game.nurse_staff:game.doctor_staff;int cost=nurse?BALANCE_NURSE_TRAINING_COST:BALANCE_DOCTOR_TRAINING_COST,best=-1;if(specialty<0||specialty>=SPECIALTIES)return ACT_BLOCKED;if(game.money<cost)return ACT_NO_MONEY;for(int i=0;i<MAX_STAFF;i++)if(s[i].active&&s[i].state==STAFF_IDLE&&(best<0||s[i].skill<s[best].skill))best=i;if(best<0)return ACT_BLOCKED;if(s[best].skill>=100)return ACT_MAX;game.money-=cost;staff_extra(nurse)[best].specialty=specialty;s[best].state=STAFF_TRAINING;s[best].training=30;return ACT_OK;}
ActionResult game_hire(int nurse){
 int *count=nurse?&game.nurses:&game.doctors,price=nurse?150:200;StaffMember *staff=nurse?game.nurse_staff:game.doctor_staff;
 if(*count>=MAX_STAFF)return ACT_MAX;
 if(*count>=game_staff_limit())return ACT_NEED_STAR;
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
