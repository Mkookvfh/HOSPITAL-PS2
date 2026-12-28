#include <libpad.h>
#include "focus.h"
#include "game.h"
#include "map.h"
#include "gfx.h"
#include "render3d.h"

enum { F_NONE, F_PATIENT, F_STAFF, F_STATION };
typedef struct { int kind,a,b; } Target; /* patient: a=slot; staff: a=nurse,b=index; station: a=x,b=y */
#define MAX_TARGETS (MAX_PAT+2*MAX_STAFF+W*H)

static Target cur;
static int savedZoom;

int focus_active(void){return cur.kind!=F_NONE;}

void staff_work_pos(int slot,float *x,float *y,int *stride){
 const Patient *p=&game.pat[slot];
 /* Pace between the head and the foot of the bed; pause at both ends. */
 int phase=(game.tick+slot*7)%48;
 float t=phase<16?0.0f:phase<24?(phase-16)/8.0f:phase<40?1.0f:1.0f-(phase-40)/8.0f;
 float u=.19f,v=.36f+.28f*t;
 int rot=game_layout_big(p->x,p->y)?game.rotation[p->y][p->x]:0;
 for(int i=0;i<rot;i++){float nu=1-v,nv=u;u=nu;v=nv;}
 *x=p->x+u;*y=p->y+v;
 if(stride)*stride=((phase>=16&&phase<24)||phase>=40)?1+((game.tick/3)&3):0;
}
static int working_on(int nurse,int index){
 for(int s=0;s<MAX_PAT;s++){int n,i=game_patient_staff(s,&n);if(i==index&&n==nurse)return s;}
 return -1;
}
static int station_busy(int x,int y){
 for(int s=0;s<MAX_PAT;s++){int n;if(game.pat[s].active&&game.pat[s].x==x&&game.pat[s].y==y&&game_patient_staff(s,&n)>=0)return 1;}
 return 0;
}
static int is_station(int x,int y){
 if(x<0||x>=W||y<0||y>=H)return 0;
 int t=game.tile[y][x];
 return (t==1&&game.nurses>0)||(t==2&&game.doctors>0)||(t==3&&game.nurses>0);
}
static int target_pos(Target t,float *x,float *y){
 if(t.kind==F_PATIENT){
  if(!game.pat[t.a].active)return 0;
  patient_pos(t.a,x,y);return 1;
 }
 if(t.kind==F_STATION){
  if(!is_station(t.a,t.b)||station_busy(t.a,t.b))return 0;
  int reception=game.tile[t.b][t.a]==1;
  *x=t.a+(reception?.5f:.21f);*y=t.b+(reception?.35f:.55f);return 1;
 }
 if(t.kind==F_STAFF){
  const StaffMember *s=t.a?&game.nurse_staff[t.b]:&game.doctor_staff[t.b];
  const StaffExtra *e=t.a?&game.nurse_extra[t.b]:&game.doctor_extra[t.b];
  if(!s->active)return 0;
  int slot=working_on(t.a,t.b);
  if(slot>=0){staff_work_pos(slot,x,y,0);return 1;}
  if(s->state==STAFF_RESTING&&e->x>=0&&e->x<W&&e->y>=0&&e->y<H){*x=e->x+.5f;*y=e->y+.5f;return 1;}
 }
 return 0;
}
static int list(Target *out){
 int n=0;float x,y;
 for(int i=0;i<MAX_PAT;i++)if(game.pat[i].active)out[n++]=(Target){F_PATIENT,i,0};
 for(int k=0;k<2;k++)for(int i=0;i<MAX_STAFF;i++){
  Target t={F_STAFF,k,i};if(target_pos(t,&x,&y))out[n++]=t;
 }
 for(int ty=0;ty<H;ty++)for(int tx=0;tx<W;tx++){
  Target t={F_STATION,tx,ty};if(target_pos(t,&x,&y))out[n++]=t;
 }
 return n;
}
static void cycle(int step){
 static Target all[MAX_TARGETS];
 int n=list(all),at=-1;
 if(!n)return;
 for(int i=0;i<n;i++)if(all[i].kind==cur.kind&&all[i].a==cur.a&&all[i].b==cur.b)at=i;
 cur=all[at<0?(step>0?0:n-1):(at+step+n)%n];
}
static void stop(void){
 if(cur.kind==F_NONE)return;
 cur.kind=F_NONE;
 camera_follow_end(savedZoom);
}
void focus_reset(void){stop();}
/* Prefer whoever stands on the cursor tile, then a patient being treated. */
static void start(void){
 static Target all[MAX_TARGETS];
 int n=list(all),best=0,bestScore=-1;float x,y;
 if(!n)return;
 for(int i=0;i<n;i++){
  if(!target_pos(all[i],&x,&y))continue;
  int score=all[i].kind==F_PATIENT?(game_patient_treating(all[i].a)?3:2):1;
  if((int)x==game.px&&(int)y==game.py)score+=10;
  if(score>bestScore){bestScore=score;best=i;}
 }
 cur=all[best];savedZoom=camzoom;camzoom=ZOOM_LEVELS-1;
}
int focus_position(float *x,float *y){
 if(cur.kind==F_NONE)return 0;
 if(target_pos(cur,x,y))return 1;
 /* A doctor or nurse who finished goes back to being the room's station. */
 if(cur.kind==F_STAFF){
  const StaffExtra *e=cur.a?&game.nurse_extra[cur.b]:&game.doctor_extra[cur.b];
  Target t={F_STATION,e->x,e->y};
  if(target_pos(t,x,y)){cur=t;return 1;}
 }
 cycle(1);
 if(target_pos(cur,x,y))return 1;
 stop();return 0;
}
int focus_input(u32 held,u32 hit){
 if(cur.kind==F_NONE){
  if(!(hit&PAD_L3))return 0;
  start();return 1;
 }
 if(hit&(PAD_L3|PAD_CIRCLE)){stop();return 1;}
 if(hit&(PAD_RIGHT|PAD_R1))cycle(1);
 if(hit&(PAD_LEFT|PAD_L1))cycle(-1);
 camera_rotate(((held&PAD_L2)?1:0)-((held&PAD_R2)?1:0));
 if(hit&PAD_SQUARE)camzoom=camzoom>=ZOOM_LEVELS-1?1:camzoom+1;
 if(hit&PAD_TRIANGLE)game.paused=!game.paused;
 if(hit&PAD_SELECT)game.fast=!game.fast;
 return 1;
}
void focus_marker(GSGLOBAL *g){
 float x,y;
 if(!focus_position(&x,&y))return;
 int b=(game.tick/3)%6;if(b>3)b=6-b;
 Point p=project(x,y,.92f);
 u64 c=col(255,215,60);
 for(int i=0;i<4;i++)gsKit_prim_sprite(g,p.x-8+i*2,p.y-14-b+i*3,p.x+8-i*2,p.y-11-b+i*3,Z_OVERLAY+6,c);
}
static void text(GSGLOBAL *g,int x,int y,const char *s,u64 c){label(g,x,y,s,1,Z_HUD,c);}
static void bar(GSGLOBAL *g,int x,int y,int v,int max,u64 c){
 rect(g,x,y,104,8,col(55,75,85));
 if(v>max)v=max;
 if(v>0&&max>0)rect(g,x+2,y+2,100*v/max,4,c);
}
void focus_panel(GSGLOBAL *g){
 float fx,fy;
 if(!focus_position(&fx,&fy))return;
 u64 white=col(235,245,245),gold=col(255,205,85),green=col(100,225,165),blue=col(115,205,245);
 rect(g,8,324,624,76,col(25,43,59));rect(g,8,324,624,2,gold);
 text(g,20,331,"กล้องติดตาม",gold);
 text(g,20,385,"ซ้าย/ขวา: เปลี่ยนคน  L2/R2: หมุน  สี่เหลี่ยม: ซูม  O: ออก",col(165,195,210));
 if(cur.kind==F_PATIENT){
  const Patient *p=&game.pat[cur.a];
  int treating=game_patient_treating(cur.a);
  const char *status=p->stage==4?"ไม่พอใจ กำลังกลับ":p->stage==3?"รักษาหายแล้ว":p->queue?"รอคิว":
   p->stage==0?"ลงทะเบียน":p->stage==1?(treating?"กำลังตรวจวินิจฉัย":"ไปห้องตรวจ"):(treating?"กำลังรักษา":"ไปห้องรักษา");
  text(g,130,331,"ผู้ป่วย",white);number(g,184,331,cur.a+1,1,white);
  text(g,220,331,status,treating?blue:green);
  text(g,20,349,game_disease_name(p->disease),white);
  text(g,20,367,"ความอดทน",white);bar(g,116,368,p->patience,100,p->patience<35?col(255,100,85):green);
  if(p->stage==1){
   text(g,230,367,"วินิจฉัย",white);bar(g,306,368,p->diagnosisConfidence,100,blue);
   number(g,418,367,p->diagnosisConfidence,1,white);text(g,442,367,"%",white);
   text(g,466,367,"ขั้น",white);number(g,498,367,p->diagnosisSteps,1,gold);text(g,507,367,"/",white);number(g,516,367,game_disease_diagnosis_steps(p->disease),1,gold);
  }else if(p->stage==2&&treating){
   text(g,230,367,"รักษา",white);bar(g,306,368,p->wait,patient_work_estimate(p),green);
  }
 }else{
  int nurse,index=-1,slot=-1;
  if(cur.kind==F_STAFF){nurse=cur.a;index=cur.b;slot=working_on(nurse,index);}
  else nurse=game.tile[cur.b][cur.a]!=2;
  text(g,130,331,nurse?"พยาบาล":"แพทย์",white);
  if(index>=0)number(g,200,331,index+1,1,white);
  if(slot>=0){
   const Patient *p=&game.pat[slot];
   text(g,230,331,nurse?"กำลังรักษาผู้ป่วย":"กำลังตรวจผู้ป่วย",blue);number(g,380,331,slot+1,1,white);
   text(g,20,349,game_disease_name(p->disease),white);
  }else if(index>=0){text(g,230,331,"กำลังพัก",green);}
  else text(g,230,331,"ประจำห้อง รอผู้ป่วย",green);
  if(index>=0){
   const StaffMember *s=nurse?&game.nurse_staff[index]:&game.doctor_staff[index];
   text(g,20,367,"ความล้า",white);bar(g,116,368,s->fatigue,100,s->fatigue>=75?col(255,100,85):gold);
   text(g,230,367,"ทักษะ",white);bar(g,306,368,s->skill,100,green);
  }
 }
}
