#include "game.h"
#include "save.h"
#include "audio.h"
#include <libmc.h>
#include <fcntl.h>
#include <string.h>
static Save data __attribute__((aligned(64)));
static u32 checksum(const Save *v){
 const unsigned char *p=(const unsigned char *)v;u32 h=2166136261u;
 for(unsigned i=12;i<sizeof(*v);i++)h=(h^p[i])*16777619u;
 return h;
}
static int syncmc(void){int result=-1;if(mcSync(MC_WAIT,NULL,&result)<0)return -100;return result;}
static int card(void){
 if(!mcok)return 0;
 int type=0,free=0,format=0;
 if(mcGetInfo(0,0,&type,&free,&format)<0)return 0;
 int r=syncmc();
 if(r==-1){if(mcGetInfo(0,0,&type,&free,&format)<0)return 0;r=syncmc();}
 return r>=0 && type==MC_TYPE_PS2 && format==MC_FORMATTED;
}
#define DIR "/BASLUS-99999HOSPITAL"
#define FILESAVE DIR "/GAME"
void savegame(void){
 if(heldFurniture){msg(6);return;}
 if(!card()){msg(3);audio_event(AUDIO_ERROR);return;}
 if(mcMkDir(0,0,DIR)<0){msg(3);return;}syncmc();
 memset(&data,0,sizeof(data));data.magic=0x48535031;data.version=8;
 data.money=money;data.doctors=doctors;data.nurses=nurses;
 memcpy(data.docFat,docFat,8);memcpy(data.nurseFat,nurseFat,8);
 memcpy(data.levels,levels,sizeof(levels));data.researchId=researchId;data.researchLeft=researchLeft;
 memcpy(data.broken,broken,sizeof(broken));data.eventWait=eventWait;data.outage=outage;data.eventSeed=eventSeed;
 data.reputation=reputation;data.angry=angry;
 data.treated=treated;data.px=px;data.py=py;data.mode=mode;data.spawn=spawn;data.fast=fast;
 memcpy(data.furniture,furn,sizeof(furn));memcpy(data.tiles,tile,sizeof(tile));memcpy(data.patients,pat,sizeof(pat));data.checksum=checksum(&data);
 if(mcOpen(0,0,FILESAVE,O_WRONLY|O_CREAT|O_TRUNC)<0){msg(3);return;}
 int fd=syncmc();if(fd<0){msg(3);return;}
 int ok=0;if(mcWrite(fd,&data,sizeof(data))>=0)ok=syncmc()==sizeof(data);
 if(mcClose(fd)>=0){if(syncmc()<0)ok=0;}else ok=0;
 msg(ok?1:3);audio_event(ok?AUDIO_SAVE:AUDIO_ERROR);
}
void loadgame(void){
 if(!card()){msg(3);return;}
 if(mcOpen(0,0,FILESAVE,O_RDONLY)<0){msg(3);return;}
 int fd=syncmc();if(fd<0){msg(3);return;}
 int ok=0;if(mcRead(fd,&data,sizeof(data))>=0)ok=syncmc()==sizeof(data);
 if(mcClose(fd)>=0)syncmc();
 if(!ok||data.magic!=0x48535031||data.version!=8||data.checksum!=checksum(&data)
 ||data.px<0||data.px>=W||data.py<0||data.py>=H||data.mode<0||data.mode>=7
 ||data.doctors<0||data.doctors>8||data.nurses<0||data.nurses>8||data.reputation<0||data.reputation>100||data.angry<0||data.money<0||data.treated<0){msg(3);return;}
 for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(data.tiles[y][x]>4 || data.furniture[y][x]>3 || (data.furniture[y][x] && data.tiles[y][x]!=4)){msg(3);return;}
 for(int i=0;i<MAX_PAT;i++){Patient *p=&data.patients[i];if(p->active &&
 (p->x<0||p->x>=W||p->y<0||p->y>=H||p->tx<0||p->tx>=W||p->ty<0||p->ty>=H||p->stage<0||p->stage>3||p->disease<0||p->disease>3||p->severity<1||p->severity>5||p->patience<1||p->patience>100||p->wealth<0||p->wealth>1||p->vip<0||p->vip>1||p->ticket<1||p->ticket>2000000000)){msg(3);return;}}
 for(int i=0;i<4;i++)if(data.levels[i]<0||data.levels[i]>3){msg(3);return;}
 if(data.researchId < -1 || data.researchId>=4 || data.researchLeft<0 || (data.researchId==-1 && data.researchLeft!=0) || (data.researchId>=0 && (data.levels[data.researchId]>=3 || data.researchLeft<1 || data.researchLeft>researchDuration[data.researchId]*(data.levels[data.researchId]+1)))){msg(3);return;}
 if(data.eventWait<0||data.eventWait>300||data.outage<0||data.outage>60){msg(3);return;}
 for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(data.broken[y][x]>1 || (data.broken[y][x] && data.tiles[y][x]!=2 && data.tiles[y][x]!=3)){msg(3);return;}
 for(int j=0;j<8;j++)if(data.docFat[j]>100||data.nurseFat[j]>100){msg(3);return;}
 memcpy(levels,data.levels,sizeof(levels));researchId=data.researchId;researchLeft=data.researchLeft;
 memcpy(broken,data.broken,sizeof(broken));eventWait=data.eventWait;outage=data.outage;eventSeed=data.eventSeed;eventNoticeTime=0;
 memcpy(docFat,data.docFat,8);memcpy(nurseFat,data.nurseFat,8);
 reputation=data.reputation;angry=data.angry;
 money=data.money;doctors=data.doctors;nurses=data.nurses;staff=doctors+nurses;
 treated=data.treated;px=data.px;py=data.py;mode=data.mode;spawn=data.spawn;fast=!!data.fast;
 memcpy(furn,data.furniture,sizeof(furn));memcpy(tile,data.tiles,sizeof(tile));memcpy(pat,data.patients,sizeof(pat));
 heldFurniture=0;heldX=-1;heldY=-1;msg(2);audio_event(AUDIO_SAVE);
}


