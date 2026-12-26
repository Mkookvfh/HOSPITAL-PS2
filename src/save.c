#include <tamtypes.h>
#include <string.h>
#include <libmc.h>
#include "game.h"
#include "save.h"

#define DIR "/BASLUS-99999HOSPITAL"
#define FILESAVE DIR "/GAME"
#define MAGIC 0x48535031
#define SAVE_SIZE 1024

/* Layout written by the first releases. Kept only so old saves still load. */
typedef struct { int active,x,y,stage,wait,tx,ty; } PatientV1;
typedef struct {
 u32 magic,version,checksum;
 int money,doctors,nurses,treated,px,py,mode,spawn,fast;
 unsigned char tiles[H][W]; PatientV1 patients[MAX_PAT];
} SaveV1;

typedef struct {
 u32 magic,version,checksum;
 int money,doctors,nurses,treated,px,py,mode,spawn,fast;
 int research,level[ROOM_TYPES],music;
 unsigned char tiles[H][W]; Patient patients[MAX_PAT];
} SaveFields;
typedef union {
 SaveFields f;
 SaveV1 v1;
 unsigned char raw[SAVE_SIZE];
} SaveFile;

_Static_assert(sizeof(SaveV1)==576,"v1 layout changed");
_Static_assert(sizeof(SaveFile)==SAVE_SIZE,"save must be 1024 bytes");

static SaveFile data __attribute__((aligned(64)));
static int ready=0;

static u32 checksum(const SaveFile *s,int size){
 u32 h=2166136261u;
 for(int i=12;i<size;i++)h=(h^s->raw[i])*16777619u;
 return h;
}
void save_init(void){ready=mcInit(MC_TYPE_MC)>=0;}
static int syncmc(void){
 int result=-1;
 if(mcSync(MC_WAIT,NULL,&result)<0)return -100;
 return result;
}
static int card(void){
 if(!ready)return 0;
 int type=0,space=0,format=0;
 if(mcGetInfo(0,0,&type,&space,&format)<0)return 0;
 int r=syncmc();
 if(r==-1){if(mcGetInfo(0,0,&type,&space,&format)<0)return 0;r=syncmc();}
 return r>=0 && type==MC_TYPE_PS2 && format==MC_FORMATTED;
}
/* mcOpen takes memory card mode bits, not the newlib O_* values. */
static int open_file(int mode){
 if(mcOpen(0,0,FILESAVE,mode)<0)return -1;
 return syncmc();
}
static int close_file(int fd){
 if(mcClose(fd)<0)return 0;
 return syncmc()>=0;
}
int save_game(int music_on){
 if(!card())return 0;
 if(mcMkDir(0,0,DIR)<0)return 0;
 int r=syncmc();
 /* sceMcResNoEntry is what an existing directory returns */
 if(r!=sceMcResSucceed && r!=sceMcResNoEntry)return 0;
 memset(&data,0,sizeof(data));
 SaveFields *s=&data.f;
 s->magic=MAGIC;s->version=2;
 s->money=game.money;s->doctors=game.doctors;s->nurses=game.nurses;
 s->treated=game.treated;s->px=game.px;s->py=game.py;s->mode=game.mode;
 s->spawn=game.spawn;s->fast=game.fast;s->research=game.research;s->music=music_on;
 memcpy(s->level,game.level,sizeof(game.level));
 memcpy(s->tiles,game.tile,sizeof(game.tile));
 memcpy(s->patients,game.pat,sizeof(game.pat));
 s->checksum=checksum(&data,SAVE_SIZE);
 int fd=open_file(sceMcFileAttrWriteable|sceMcFileCreateFile);
 if(fd<0)return 0;
 int ok=0;
 if(mcWrite(fd,&data,SAVE_SIZE)>=0)ok=syncmc()==SAVE_SIZE;
 if(!close_file(fd))ok=0;
 return ok;
}
/* Turn a loaded v1 file into the current fields. */
static void from_v1(void){
 static SaveV1 old;
 old=data.v1;
 memset(&data,0,sizeof(data));
 SaveFields *s=&data.f;
 s->money=old.money;s->doctors=old.doctors;s->nurses=old.nurses;
 s->treated=old.treated;s->px=old.px;s->py=old.py;s->mode=old.mode;
 s->spawn=old.spawn;s->fast=old.fast;s->music=1;
 memcpy(s->tiles,old.tiles,sizeof(old.tiles));
 for(int i=0;i<MAX_PAT;i++){
  memcpy(&s->patients[i],&old.patients[i],sizeof(PatientV1));
  s->patients[i].disease=i%DISEASES; /* v1 derived it from the slot */
 }
}
static int valid(const SaveFields *s){
 if(s->px<0||s->px>=W||s->py<0||s->py>=H||s->mode<0||s->mode>=4)return 0;
 if(s->doctors<0||s->doctors>MAX_STAFF||s->nurses<0||s->nurses>MAX_STAFF)return 0;
 if(s->money<0||s->treated<0||s->research<0||s->spawn<0)return 0;
 for(int i=0;i<ROOM_TYPES;i++)if(s->level[i]<0||s->level[i]>MAX_LEVEL)return 0;
 for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(s->tiles[y][x]>4)return 0;
 for(int i=0;i<MAX_PAT;i++){
  const Patient *p=&s->patients[i];
  if(!p->active)continue;
  if(p->x<0||p->x>=W||p->y<0||p->y>=H||p->tx<0||p->tx>=W||p->ty<0||p->ty>=H)return 0;
  if(p->stage<0||p->stage>3||p->disease<0||p->disease>=DISEASES)return 0;
 }
 return 1;
}
int load_game(int *music_on){
 if(!card())return 0;
 int fd=open_file(sceMcFileAttrReadable);
 if(fd<0)return 0;
 int n=-1;
 memset(&data,0,sizeof(data));
 if(mcRead(fd,&data,SAVE_SIZE)>=0)n=syncmc();
 close_file(fd);
 if(n<(int)sizeof(SaveV1)||data.f.magic!=MAGIC)return 0;
 if(data.f.version==1 && n==(int)sizeof(SaveV1)){
  if(data.f.checksum!=checksum(&data,n))return 0;
  from_v1();
 }else if(data.f.version==2 && n==SAVE_SIZE){
  if(data.f.checksum!=checksum(&data,n))return 0;
 }else return 0;
 const SaveFields *s=&data.f;
 if(!valid(s))return 0;
 game.money=s->money;game.doctors=s->doctors;game.nurses=s->nurses;
 game.treated=s->treated;game.px=s->px;game.py=s->py;game.mode=s->mode;
 game.spawn=s->spawn;game.fast=!!s->fast;game.research=s->research;
 memcpy(game.level,s->level,sizeof(game.level));
 memcpy(game.tile,s->tiles,sizeof(game.tile));
 memcpy(game.pat,s->patients,sizeof(game.pat));
 *music_on=!!s->music;
 return 1;
}
