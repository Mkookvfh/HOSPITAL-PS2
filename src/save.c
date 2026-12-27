#include <tamtypes.h>
#include <string.h>
#include <stddef.h>
#include <libmc.h>
#include "game.h"
#include "save.h"
#include "audio.h"

#define DIR "/BASLUS-99999HOSPITAL"
#define FILESAVE DIR "/GAME"
#define MAGIC 0x48535031u
#define OLD_SIZE 1024
#define LEGACY_SAVE_SIZE 1536
#define SAVE_V7_SIZE 2048
#define SAVE_SIZE 2560

typedef struct { int active,x,y,stage,wait,tx,ty; } PatientV1;
typedef struct { int active,x,y,stage,wait,tx,ty,disease; } PatientV2;
typedef struct {int active,x,y,stage,wait,tx,ty,disease;int severity,patience,wealth,vip,ticket,queue;} PatientLegacy;
typedef struct {int active,x,y,stage,wait,tx,ty,disease;int severity,patience,wealth,vip,ticket,queue,satisfaction,mood,scene;} PatientV8;
typedef struct {
 u32 magic,version,checksum;
 int money,doctors,nurses,treated,px,py,mode,spawn,fast;
 unsigned char tiles[H][W];PatientV1 patients[MAX_PAT];
} SaveV1;
typedef struct {
 u32 magic,version,checksum;
 int money,doctors,nurses,treated,px,py,mode,spawn,fast;
 int research,level[ROOM_TYPES],music;
 unsigned char tiles[H][W];PatientV2 patients[MAX_PAT];
} SaveV2;
typedef struct {
 u32 magic,version,checksum;
 int money,doctors,nurses,treated,px,py,mode,spawn,fast;
 int research,level[ROOM_TYPES],music;
 int reputation,angry,eventWait,outage,eventNotice,eventNoticeTime;
 unsigned int eventSeed,nextTicket;
 unsigned char tiles[H][W],broken[H][W];PatientLegacy patients[MAX_PAT];
} SaveV3;
typedef struct { int active,fatigue,state; } StaffMemberV4;
typedef struct { int active,fatigue,state,skill; } StaffMemberV5;
typedef struct {
 u32 magic,version,checksum;
 int money,doctors,nurses,treated,px,py,mode,spawn,fast;
 int research,level[ROOM_TYPES],music;
 int reputation,angry,eventWait,outage,eventNotice,eventNoticeTime;
 unsigned int eventSeed,nextTicket;
 unsigned char tiles[H][W],broken[H][W];PatientLegacy patients[MAX_PAT];
 StaffMemberV4 doctor_staff[MAX_STAFF],nurse_staff[MAX_STAFF];
} SaveV4;
typedef struct {
 u32 magic,version,checksum;
 int money,doctors,nurses,treated,px,py,mode,spawn,fast;
 int research,level[ROOM_TYPES],music;
 int reputation,angry,eventWait,outage,eventNotice,eventNoticeTime;
 unsigned int eventSeed,nextTicket;
 unsigned char tiles[H][W],broken[H][W];PatientLegacy patients[MAX_PAT];
 StaffMemberV5 doctor_staff[MAX_STAFF],nurse_staff[MAX_STAFF];
} SaveV5;
typedef struct {
 u32 magic,version,checksum;
 int money,doctors,nurses,treated,px,py,mode,spawn,fast;
 int research,level[ROOM_TYPES],music;
 int reputation,angry,eventWait,outage,eventNotice,eventNoticeTime;
 unsigned int eventSeed,nextTicket;
 unsigned char tiles[H][W],broken[H][W];PatientV8 patients[MAX_PAT];
 StaffMember doctor_staff[MAX_STAFF],nurse_staff[MAX_STAFF];
} SaveV6;
typedef struct {
 u32 magic,version,checksum;
 int money,doctors,nurses,treated,px,py,mode,spawn,fast;
 int research,level[ROOM_TYPES],music;
 int reputation,angry,eventWait,outage,eventNotice,eventNoticeTime;
 unsigned int eventSeed,nextTicket;
 unsigned char tiles[H][W],broken[H][W];PatientV8 patients[MAX_PAT];
 StaffMember doctor_staff[MAX_STAFF],nurse_staff[MAX_STAFF];
} SaveV7;
typedef struct {
 u32 magic,version,checksum;
 int money,doctors,nurses,treated,px,py,mode,spawn,fast;
 int research,level[ROOM_TYPES],music;
 int reputation,angry,eventWait,outage,eventNotice,eventNoticeTime;
 unsigned int eventSeed,nextTicket;
 unsigned char tiles[H][W],broken[H][W];PatientV8 patients[MAX_PAT];
 StaffMember doctor_staff[MAX_STAFF],nurse_staff[MAX_STAFF];
 int janitors;Janitor janitor[MAX_JANITORS];unsigned char dirt[H][W];
} SaveV8;
typedef struct { SaveV8 base; int tech,researchTime; } SaveV9;
typedef struct { SaveV9 base; int researchMask,researchProject; } SaveV10;
typedef struct { SaveV10 base; int seenTips; } SaveV11;
typedef struct { int confidence,steps,progress,forced; } PatientDiagnosisV12;
typedef struct { SaveV11 base; PatientDiagnosisV12 diagnosis[MAX_PAT]; } SaveV12;
typedef struct { SaveV12 base; int doctorSpec[MAX_STAFF],nurseSpec[MAX_STAFF]; } SaveV13;
typedef struct { SaveV13 base; unsigned char layout[H][W]; } SaveV14;
typedef struct { SaveV14 base; int earnedStars; } SaveV15;
typedef struct { SaveV15 base; int emergencyTime,emergencyStart,emergencyResult; } SaveV16;
typedef union { SaveV16 v16; SaveV15 v15; SaveV14 v14; SaveV13 v13;SaveV12 v12;SaveV11 v11;SaveV10 v10;SaveV1 v1;SaveV2 v2;SaveV3 v3;SaveV4 v4;SaveV5 v5;SaveV6 v6;SaveV7 v7;SaveV8 v8;SaveV9 v9;unsigned char raw[SAVE_SIZE]; } SaveFile;
_Static_assert(sizeof(SaveV1)==576,"v1 save layout changed");
_Static_assert(sizeof(SaveV2)==644,"v2 save layout changed");
_Static_assert(sizeof(SaveV3)<=SAVE_SIZE,"v3 save exceeds buffer");
_Static_assert(sizeof(SaveV4)<=SAVE_SIZE,"v4 save exceeds buffer");
_Static_assert(sizeof(SaveV5)<=SAVE_SIZE,"v5 save exceeds buffer");
_Static_assert(sizeof(SaveV6)<=SAVE_SIZE,"v6 save exceeds buffer");
_Static_assert(sizeof(SaveV7)<=SAVE_V7_SIZE,"v7 save exceeds legacy buffer");
_Static_assert(sizeof(SaveV9)<=SAVE_SIZE,"v9 save exceeds buffer");
_Static_assert(sizeof(SaveV8)<=SAVE_SIZE,"v8 save exceeds buffer");
_Static_assert(sizeof(SaveV12)<=SAVE_SIZE,"v12 save exceeds buffer");
_Static_assert(sizeof(SaveV16)<=SAVE_SIZE,"v16 save exceeds buffer");
_Static_assert(sizeof(SaveV15)<=SAVE_SIZE,"v15 save exceeds buffer");
_Static_assert(sizeof(SaveV14)<=SAVE_SIZE,"v14 save exceeds buffer");
_Static_assert(sizeof(SaveV13)<=SAVE_SIZE,"v13 save exceeds buffer");
_Static_assert(sizeof(SaveFile)==SAVE_SIZE,"save buffer size changed");

static SaveFile data __attribute__((aligned(64)));
static int ready=0;
static void store_patient_v8(PatientV8 *d,const Patient *p){
 d->active=p->active;d->x=p->x;d->y=p->y;d->stage=p->stage;d->wait=p->wait;d->tx=p->tx;d->ty=p->ty;d->disease=p->disease;
 d->severity=p->severity;d->patience=p->patience;d->wealth=p->wealth;d->vip=p->vip;d->ticket=p->ticket;d->queue=p->queue;
 d->satisfaction=p->satisfaction;d->mood=p->mood;d->scene=p->scene;
}
static void restore_patient_v8(Patient *d,const PatientV8 *a){
 d->active=a->active;d->x=a->x;d->y=a->y;d->stage=a->stage;d->wait=a->wait;d->tx=a->tx;d->ty=a->ty;d->disease=a->disease;
 d->severity=a->severity;d->patience=a->patience;d->wealth=a->wealth;d->vip=a->vip;d->ticket=a->ticket;d->queue=a->queue;
 d->satisfaction=a->satisfaction;d->mood=a->mood;d->scene=a->scene;
 d->diagnosisConfidence=0;d->diagnosisSteps=0;d->diagnosisProgress=0;d->diagnosisForced=0;
}
static u32 checksum(const SaveFile *s,int size){
 u32 h=2166136261u;for(int i=12;i<size;i++)h=(h^s->raw[i])*16777619u;return h;
}
void save_init(void){ready=mcInit(MC_TYPE_MC)>=0;}
static int syncmc(void){int result=-1;if(mcSync(MC_WAIT,NULL,&result)<0)return -100;return result;}
static int card(void){
 if(!ready)return 0;int type=0,space=0,format=0;
 if(mcGetInfo(0,0,&type,&space,&format)<0)return 0;int r=syncmc();
 if(r==-1){if(mcGetInfo(0,0,&type,&space,&format)<0)return 0;r=syncmc();}
 return r>=0&&type==MC_TYPE_PS2&&format==MC_FORMATTED;
}
static int open_file(int mode){if(mcOpen(0,0,FILESAVE,mode)<0)return -1;return syncmc();}
static int close_file(int fd){if(mcClose(fd)<0)return 0;return syncmc()>=0;}
int save_game(int music_on){
 if(!card())return 0;
 if(mcMkDir(0,0,DIR)<0)return 0;
 int r=syncmc();if(r!=sceMcResSucceed&&r!=sceMcResNoEntry)return 0;
 memset(&data,0,sizeof(data));SaveV8 *s=&data.v8;
 s->magic=MAGIC;s->version=16;data.v15.earnedStars=game_star_count();data.v16.emergencyTime=game.emergencyTime;data.v16.emergencyStart=game.emergencyStart;data.v16.emergencyResult=game.emergencyResult;for(int y=0;y<H;y++)for(int x=0;x<W;x++)data.v14.layout[y][x]=game.furniture[y][x]|(game.rotation[y][x]<<3)|(game.door[y][x]<<5);for(int i=0;i<MAX_STAFF;i++){data.v13.doctorSpec[i]=game.doctor_extra[i].specialty;data.v13.nurseSpec[i]=game.nurse_extra[i].specialty;}data.v11.seenTips=game.seenTips;data.v9.tech=game.tech;data.v9.researchTime=game.researchTime;data.v10.researchMask=game.researchMask;data.v10.researchProject=game.researchProject;s->money=game.money;s->doctors=game.doctors;s->nurses=game.nurses;
 s->treated=game.treated;s->px=game.px;s->py=game.py;s->mode=game.mode;s->spawn=game.spawn;s->fast=game.fast;
 s->research=game.research;s->music=music_on;memcpy(s->level,game.level,sizeof(game.level));
 s->reputation=game.reputation;s->angry=game.angry;s->eventWait=game.eventWait;s->outage=game.outage;
 s->eventNotice=game.eventNotice;s->eventNoticeTime=game.eventNoticeTime;
 s->eventSeed=game.eventSeed;s->nextTicket=game.nextTicket;
 memcpy(s->tiles,game.tile,sizeof(game.tile));memcpy(s->broken,game.broken,sizeof(game.broken));
 for(int i=0;i<MAX_PAT;i++){
  store_patient_v8(&s->patients[i],&game.pat[i]);
  data.v12.diagnosis[i].confidence=game.pat[i].diagnosisConfidence;
  data.v12.diagnosis[i].steps=game.pat[i].diagnosisSteps;
  data.v12.diagnosis[i].progress=game.pat[i].diagnosisProgress;
  data.v12.diagnosis[i].forced=game.pat[i].diagnosisForced;
 }
 memcpy(s->doctor_staff,game.doctor_staff,sizeof(game.doctor_staff));memcpy(s->nurse_staff,game.nurse_staff,sizeof(game.nurse_staff));
 s->janitors=game.janitors;memcpy(s->janitor,game.janitor,sizeof(game.janitor));memcpy(s->dirt,game.dirt,sizeof(game.dirt));
 s->checksum=checksum(&data,SAVE_SIZE);
 int fd=open_file(sceMcFileAttrWriteable|sceMcFileCreateFile);if(fd<0)return 0;
 int ok=0;if(mcWrite(fd,&data,SAVE_SIZE)>=0)ok=syncmc()==SAVE_SIZE;
 if(!close_file(fd))ok=0;
 if(ok)audio_play(SFX_SAVE);else audio_play(SFX_ERROR);
 return ok;
}
static void init_staff(StaffMember *staff,int count,int nurse);
static void from_v1(void){
 SaveV1 old=data.v1;memset(&data,0,sizeof(data));SaveV8 *s=&data.v8;
 s->magic=MAGIC;s->version=8;s->money=old.money;s->doctors=old.doctors;s->nurses=old.nurses;
 s->treated=old.treated;s->px=old.px;s->py=old.py;s->mode=old.mode;s->spawn=old.spawn;s->fast=old.fast;
 s->music=1;s->reputation=50;s->eventWait=180;s->eventSeed=0x51a7u;s->nextTicket=MAX_PAT+1;
 memcpy(s->tiles,old.tiles,sizeof(old.tiles));
 for(int i=0;i<MAX_PAT;i++){PatientV1 *a=&old.patients[i];PatientV8 *p=&s->patients[i];
  p->active=a->active;p->x=a->x;p->y=a->y;p->stage=a->stage;p->wait=a->wait;p->tx=a->tx;p->ty=a->ty;
  p->disease=i%4;p->severity=1;p->patience=100;p->ticket=i+1;p->satisfaction=70;
 }
 init_staff(s->doctor_staff,s->doctors,0);init_staff(s->nurse_staff,s->nurses,1);
}
static void from_v2(void){
 SaveV2 old=data.v2;memset(&data,0,sizeof(data));SaveV8 *s=&data.v8;
 s->magic=MAGIC;s->version=8;s->money=old.money;s->doctors=old.doctors;s->nurses=old.nurses;
 s->treated=old.treated;s->px=old.px;s->py=old.py;s->mode=old.mode;s->spawn=old.spawn;s->fast=old.fast;
 s->research=old.research;s->music=old.music;memcpy(s->level,old.level,sizeof(old.level));
 s->reputation=50;s->eventWait=180;s->eventSeed=0x51a7u;s->nextTicket=MAX_PAT+1;memcpy(s->tiles,old.tiles,sizeof(old.tiles));
 for(int i=0;i<MAX_PAT;i++){PatientV2 *a=&old.patients[i];PatientV8 *p=&s->patients[i];
  p->active=a->active;p->x=a->x;p->y=a->y;p->stage=a->stage;p->wait=a->wait;p->tx=a->tx;p->ty=a->ty;
  p->disease=a->disease;p->severity=1;p->patience=100;p->ticket=i+1;p->satisfaction=70;
 }
 init_staff(s->doctor_staff,s->doctors,0);init_staff(s->nurse_staff,s->nurses,1);
}
static void init_staff(StaffMember *staff,int count,int nurse){
 memset(staff,0,sizeof(StaffMember)*MAX_STAFF);if(count>MAX_STAFF)count=MAX_STAFF;
 for(int i=0;i<count;i++){staff[i].active=1;staff[i].state=STAFF_IDLE;staff[i].skill=50;staff[i].salary=nurse?60:80;staff[i].happiness=100;}
}
static void copy_patient(PatientV8 *d,const PatientLegacy *a){d->active=a->active;d->x=a->x;d->y=a->y;d->stage=a->stage;d->wait=a->wait;d->tx=a->tx;d->ty=a->ty;d->disease=a->disease;d->severity=a->severity;d->patience=a->patience;d->wealth=a->wealth;d->vip=a->vip;d->ticket=a->ticket;d->queue=a->queue;d->satisfaction=70;d->mood=0;d->scene=0;}
static void from_v3(void){
 SaveV3 old=data.v3;memset(&data,0,sizeof(data));SaveV8 *s=&data.v8;
 memcpy(s,&old,offsetof(SaveV3,patients));for(int i=0;i<MAX_PAT;i++)copy_patient(&s->patients[i],&old.patients[i]);s->version=8;
 init_staff(s->doctor_staff,s->doctors,0);init_staff(s->nurse_staff,s->nurses,1);
}
static void from_v4(void){
 SaveV4 old=data.v4;memset(&data,0,sizeof(data));SaveV8 *s=&data.v8;
 memcpy(s,&old,offsetof(SaveV4,patients));for(int i=0;i<MAX_PAT;i++)copy_patient(&s->patients[i],&old.patients[i]);s->version=8;
 for(int i=0;i<MAX_STAFF;i++){
  s->doctor_staff[i].active=old.doctor_staff[i].active;
  s->doctor_staff[i].fatigue=old.doctor_staff[i].fatigue;
  s->doctor_staff[i].state=old.doctor_staff[i].state;
  s->doctor_staff[i].skill=50;s->doctor_staff[i].salary=80;s->doctor_staff[i].happiness=100;
  s->nurse_staff[i].active=old.nurse_staff[i].active;
  s->nurse_staff[i].fatigue=old.nurse_staff[i].fatigue;
  s->nurse_staff[i].state=old.nurse_staff[i].state;
  s->nurse_staff[i].skill=50;s->nurse_staff[i].salary=60;s->nurse_staff[i].happiness=100;
 }
}
static int valid(const SaveV8 *s){
 if(s->px<0||s->px>=W||s->py<0||s->py>=H||s->mode<0||s->mode>=7||s->janitors<0||s->janitors>MAX_JANITORS)return 0;
 int jc=0;for(int j=0;j<MAX_JANITORS;j++){const Janitor *a=&s->janitor[j];if(a->active<0||a->active>1||a->fatigue<0||a->fatigue>100||a->x<0||a->x>=W||a->y<0||a->y>=H)return 0;jc+=a->active;}if(jc!=s->janitors)return 0;
 for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(s->dirt[y][x]>100)return 0;
 if(s->doctors<0||s->doctors>MAX_STAFF||s->nurses<0||s->nurses>MAX_STAFF)return 0;
 if(s->money<0||s->treated<0||s->research<0||s->spawn<0||s->reputation<0||s->reputation>100||s->angry<0)return 0;
 if(s->eventWait<0||s->eventWait>300||s->outage<0||s->outage>60||s->eventNotice<0||s->eventNotice>20||s->eventNoticeTime<0||s->eventNoticeTime>180||s->nextTicket<1||s->nextTicket>2000000000u)return 0;
 for(int i=0;i<ROOM_TYPES;i++)if(s->level[i]<0||s->level[i]>MAX_LEVEL)return 0;
 int dc=0,nc=0;for(int i=0;i<MAX_STAFF;i++){
  const StaffMember *d=&s->doctor_staff[i],*n=&s->nurse_staff[i];
  if(d->active<0||d->active>1||d->fatigue<0||d->fatigue>100||d->state<STAFF_IDLE||d->state>STAFF_TRAINING||d->skill<0||d->skill>100||d->salary<0||d->salary>500||d->happiness<0||d->happiness>100||d->training<0||d->training>30)return 0;
  if(n->active<0||n->active>1||n->fatigue<0||n->fatigue>100||n->state<STAFF_IDLE||n->state>STAFF_TRAINING||n->skill<0||n->skill>100||n->salary<0||n->salary>500||n->happiness<0||n->happiness>100||n->training<0||n->training>30)return 0;
  dc+=!!d->active;nc+=!!n->active;
 }if(dc!=s->doctors||nc!=s->nurses)return 0;
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  if(s->tiles[y][x]>10||s->broken[y][x]>1)return 0;
  int t=s->tiles[y][x];
  if(t>=6&&t<=8){
   int found=0;
   for(int dy=0;dy<=1;dy++)for(int dx=0;dx<=1;dx++){
    int a=x-dx,b=y-dy;
    if(a<0||b<0||a+1>=W||b+1>=H)continue;
    if(s->tiles[b][a]==t-5&&s->tiles[b][a+1]==t&&s->tiles[b+1][a]==t&&s->tiles[b+1][a+1]==t)found=1;
   }
   if(!found)return 0;
  }
  if(s->broken[y][x]&&s->tiles[y][x]!=2&&s->tiles[y][x]!=3)return 0;
 }
 for(int i=0;i<MAX_PAT;i++){const PatientV8 *p=&s->patients[i];if(!p->active)continue;
  if(p->x<0||p->x>=W||p->y<0||p->y>=H||p->tx<0||p->tx>=W||p->ty<0||p->ty>=H||
   p->stage<0||p->stage>4||p->disease<0||p->disease>=DISEASES||p->severity<1||p->severity>5||
   p->patience<0||p->patience>100||p->satisfaction<0||p->satisfaction>100||p->mood<0||p->mood>3||p->scene<0||p->scene>24||p->wealth<0||p->wealth>1||p->vip<0||p->vip>1||p->ticket<1||p->queue<0||p->queue>1)return 0;
 }
 return 1;
}
int load_game(int *music_on){
 if(!card())return 0;int fd=open_file(sceMcFileAttrReadable);if(fd<0)return 0;
 int n=-1;memset(&data,0,sizeof(data));if(mcRead(fd,&data,SAVE_SIZE)>=0)n=syncmc();close_file(fd);
 if(n==(int)sizeof(SaveV1)&&data.v1.magic==MAGIC&&data.v1.version==1){
  if(data.v1.checksum!=checksum(&data,n))return 0;from_v1();
 }else if(n==OLD_SIZE&&data.v2.magic==MAGIC&&data.v2.version==2){
  if(data.v2.checksum!=checksum(&data,OLD_SIZE))return 0;from_v2();
 }else if(n==LEGACY_SAVE_SIZE&&data.v3.magic==MAGIC&&data.v3.version==3){
  if(data.v3.checksum!=checksum(&data,LEGACY_SAVE_SIZE))return 0;from_v3();
 }else if(n==LEGACY_SAVE_SIZE&&data.v4.magic==MAGIC&&data.v4.version==4){
  if(data.v4.checksum!=checksum(&data,LEGACY_SAVE_SIZE))return 0;from_v4();
 }else if(n==LEGACY_SAVE_SIZE&&data.v5.magic==MAGIC&&data.v5.version==5){
  if(data.v5.checksum!=checksum(&data,LEGACY_SAVE_SIZE))return 0;
  SaveV5 old=data.v5;memset(&data,0,sizeof(data));SaveV8 *v=&data.v8;
  memcpy(v,&old,offsetof(SaveV5,patients));for(int i=0;i<MAX_PAT;i++)copy_patient(&v->patients[i],&old.patients[i]);v->version=8;
  for(int i=0;i<MAX_STAFF;i++){
   v->doctor_staff[i].active=old.doctor_staff[i].active;v->doctor_staff[i].fatigue=old.doctor_staff[i].fatigue;v->doctor_staff[i].state=old.doctor_staff[i].state;v->doctor_staff[i].skill=old.doctor_staff[i].skill;v->doctor_staff[i].salary=80;v->doctor_staff[i].happiness=100;
   v->nurse_staff[i].active=old.nurse_staff[i].active;v->nurse_staff[i].fatigue=old.nurse_staff[i].fatigue;v->nurse_staff[i].state=old.nurse_staff[i].state;v->nurse_staff[i].skill=old.nurse_staff[i].skill;v->nurse_staff[i].salary=60;v->nurse_staff[i].happiness=100;
  }
 }else if(n==SAVE_V7_SIZE&&data.v6.magic==MAGIC&&data.v6.version==6){
  if(data.v6.checksum!=checksum(&data,SAVE_V7_SIZE))return 0;
  SaveV6 old=data.v6;memset(&data,0,sizeof(data));SaveV8 *v=&data.v8;
  memcpy(v,&old,offsetof(SaveV6,patients));memcpy(v->patients,old.patients,sizeof(old.patients));
  memcpy(v->doctor_staff,old.doctor_staff,sizeof(old.doctor_staff));memcpy(v->nurse_staff,old.nurse_staff,sizeof(old.nurse_staff));v->version=8;
 }else if(n==SAVE_V7_SIZE&&data.v7.magic==MAGIC&&data.v7.version==7){
  if(data.v7.checksum!=checksum(&data,SAVE_V7_SIZE))return 0;
  SaveV7 old=data.v7;memset(&data,0,sizeof(data));SaveV8 *v=&data.v8;memcpy(v,&old,sizeof(old));v->version=8;
 }else if(n==SAVE_SIZE&&data.v8.magic==MAGIC&&data.v8.version==8){if(data.v8.checksum!=checksum(&data,SAVE_SIZE))return 0;
  data.v9.tech=0;data.v9.researchTime=0;
 }else if(n==SAVE_SIZE&&data.v9.base.magic==MAGIC&&(data.v9.base.version==9||data.v9.base.version==10||data.v9.base.version==11||data.v9.base.version==12||data.v9.base.version==13||data.v9.base.version==14||data.v9.base.version==15||data.v9.base.version==16)){
  if(data.v9.base.checksum!=checksum(&data,SAVE_SIZE))return 0;
  if(data.v9.base.version==9){
   int old=data.v9.tech,left=data.v9.researchTime;
   if(old<0||old>4||left<0||(left>0&&(old>=4||left>game_research_duration(old*3))))return 0;
   data.v10.researchMask=0;for(int i=0;i<old;i++)data.v10.researchMask|=1<<(i*3);
   data.v10.researchProject=left>0?old*3:-1;
  }else{
   int mask=data.v10.researchMask,project=data.v10.researchProject,count=0;
   if(mask<0||mask>=(1<<TECH_COUNT))return 0;
   for(int i=0;i<TECH_COUNT;i++)if(mask&(1<<i)){count++;if(i%3 && !(mask&(1<<(i-1))))return 0;}
   if(count!=data.v9.tech||data.v9.researchTime<0)return 0;
   if(data.v9.researchTime>0){if(project<0||project>=TECH_COUNT||(mask&(1<<project))||(project%3&&!(mask&(1<<(project-1))))||data.v9.researchTime>game_research_duration(project))return 0;}
   else if(project!=-1)return 0;
  }
 }else return 0;
 if(data.v8.version!=9&&data.v8.version!=10&&data.v8.version!=11&&data.v8.version!=12&&data.v8.version!=13&&data.v8.version!=14&&data.v8.version!=15&&data.v8.version!=16){data.v9.tech=0;data.v9.researchTime=0;data.v10.researchMask=0;data.v10.researchProject=-1;}
 SaveV8 *s=&data.v8;if(!valid(s))return 0;
 if((s->version==11||s->version==12||s->version==13||s->version>=14) && (data.v11.seenTips<0||data.v11.seenTips>31))return 0;
 if(s->version>=14)for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  int v=data.v14.layout[y][x],f=v&7,r=(v>>3)&3,d=v>>5;
  if(f>4||r>3||d>4||(d&&f))return 0;
  if((f||d)&&!(s->tiles[y][x]==7||s->tiles[y][x]==8||s->tiles[y][x]==2||s->tiles[y][x]==3))return 0;
 }
 if(s->version>=12)for(int i=0;i<MAX_PAT;i++){
  PatientDiagnosisV12 *d=&data.v12.diagnosis[i];
  if(d->confidence<0||d->confidence>100||d->steps<0||d->steps>2||d->progress<0||d->progress>16||d->forced<0||d->forced>1)return 0;
 }
 if(s->version==13||s->version>=14)for(int i=0;i<MAX_STAFF;i++)if(data.v13.doctorSpec[i]<0||data.v13.doctorSpec[i]>=SPECIALTIES||data.v13.nurseSpec[i]<0||data.v13.nurseSpec[i]>=SPECIALTIES)return 0;
 if(s->version>=15&&(data.v15.earnedStars<0||data.v15.earnedStars>3))return 0;
 if(s->version>=16&&(data.v16.emergencyTime<0||data.v16.emergencyTime>120||data.v16.emergencyStart<0||data.v16.emergencyStart>s->treated||data.v16.emergencyResult<0||data.v16.emergencyResult>3))return 0;
 game.emergencyTime=s->version>=16?data.v16.emergencyTime:0;
 game.emergencyStart=s->version>=16?data.v16.emergencyStart:0;
 game.emergencyResult=s->version>=16?data.v16.emergencyResult:0;
 game.earnedStars=s->version>=15?data.v15.earnedStars:0;
 game.seenTips=(s->version>=11)?data.v11.seenTips:31;
 game.tech=data.v9.tech;game.researchTime=data.v9.researchTime;game.researchMask=data.v10.researchMask;game.researchProject=data.v10.researchProject;
 game.money=s->money;game.doctors=s->doctors;game.nurses=s->nurses;game.treated=s->treated;
 game.px=s->px;game.py=s->py;game.mode=s->mode;game.spawn=s->spawn;game.fast=!!s->fast;
 game.research=s->research;game.reputation=s->reputation;game.angry=s->angry;
 game.eventWait=s->eventWait;game.outage=s->outage;game.eventNotice=s->eventNotice;game.eventNoticeTime=s->eventNoticeTime;
 game.eventSeed=s->eventSeed;game.nextTicket=s->nextTicket;
 memcpy(game.level,s->level,sizeof(game.level));memcpy(game.tile,s->tiles,sizeof(game.tile));
 memcpy(game.broken,s->broken,sizeof(game.broken));
 if(s->version>=14){for(int y=0;y<H;y++)for(int x=0;x<W;x++){int v=data.v14.layout[y][x];game.furniture[y][x]=v&7;game.rotation[y][x]=(v>>3)&3;game.door[y][x]=v>>5;}}else game_layout_defaults();
 for(int i=0;i<MAX_PAT;i++){
  restore_patient_v8(&game.pat[i],&s->patients[i]);
  if(s->version>=12){
   game.pat[i].diagnosisConfidence=data.v12.diagnosis[i].confidence;
   game.pat[i].diagnosisSteps=data.v12.diagnosis[i].steps;
   game.pat[i].diagnosisProgress=data.v12.diagnosis[i].progress;
   game.pat[i].diagnosisForced=data.v12.diagnosis[i].forced;
  }else if(game.pat[i].active&&game.pat[i].stage>=2&&game.pat[i].stage<=3){
   game.pat[i].diagnosisConfidence=100;
   game.pat[i].diagnosisSteps=game_disease_diagnosis_steps(game.pat[i].disease);
  }
 }
 memcpy(game.doctor_staff,s->doctor_staff,sizeof(game.doctor_staff));memcpy(game.nurse_staff,s->nurse_staff,sizeof(game.nurse_staff));
 game.janitors=s->janitors;memcpy(game.janitor,s->janitor,sizeof(game.janitor));memcpy(game.dirt,s->dirt,sizeof(game.dirt));
 /* Staff-to-patient links and walking reservations are transient.
    Rebuild them on the next FIFO tick instead of restoring orphaned
    STAFF_TREATING states or stale destinations. */
 for(int i=0;i<MAX_STAFF;i++){
  if(game.doctor_staff[i].state==STAFF_TREATING)game.doctor_staff[i].state=STAFF_IDLE;
  if(game.nurse_staff[i].state==STAFF_TREATING)game.nurse_staff[i].state=STAFF_IDLE;
 }
 for(int i=0;i<MAX_PAT;i++){
  Patient *p=&game.pat[i];
  if(p->active&&p->stage>=0&&p->stage<=2){
   p->tx=p->x;p->ty=p->y;p->queue=1;
  }
 }
 game_queue_reset();
 for(int i=0;i<MAX_STAFF;i++){
  game.doctor_extra[i].specialty=s->version>=13?data.v13.doctorSpec[i]:0;
  game.nurse_extra[i].specialty=s->version>=13?data.v13.nurseSpec[i]:0;
 }
 *music_on=!!s->music;audio_play(SFX_SAVE);return 1;
}