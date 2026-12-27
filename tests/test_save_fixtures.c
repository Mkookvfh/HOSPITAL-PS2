/*
 * Binary migration fixtures for every historical save version.
 * This includes the production save.c so fixtures use its exact packed-by-C
 * legacy structs, checksums, and production load_game() implementation.
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/save.c"

Game game;

static unsigned char fixture[SAVE_SIZE];
static int fixture_size;
static int pending_result;

int mcInit(int type){(void)type;return 0;}
int mcSync(int mode,int *cmd,int *result){(void)mode;(void)cmd;if(result)*result=pending_result;pending_result=0;return 0;}
int mcGetInfo(int port,int slot,int *type,int *free_space,int *format){
 (void)port;(void)slot;if(type)*type=MC_TYPE_PS2;if(free_space)*free_space=100;if(format)*format=MC_FORMATTED;return 0;
}
int mcMkDir(int port,int slot,const char *name){(void)port;(void)slot;(void)name;return 0;}
int mcOpen(int port,int slot,const char *name,int mode){(void)port;(void)slot;(void)name;(void)mode;return 7;}
int mcClose(int fd){(void)fd;return 0;}
int mcRead(int fd,void *buffer,int size){
 (void)fd;if(size<fixture_size)return -1;memcpy(buffer,fixture,(size_t)fixture_size);pending_result=fixture_size;return fixture_size;
}
int mcWrite(int fd,const void *buffer,int size){(void)fd;(void)buffer;return size;}
void audio_play(Sfx sound){(void)sound;}
int game_star_count(void){return 0;}
int game_research_duration(int tech){(void)tech;return 100;}
int game_disease_diagnosis_steps(int disease){(void)disease;return 1;}
void game_queue_reset(void){}
void game_layout_defaults(void){}

static void put_common(int version){
 SaveV8 *s=&data.v8;
 s->magic=MAGIC;s->version=(u32)version;s->money=1000+version;
 s->doctors=0;s->nurses=0;s->treated=0;s->px=2;s->py=3;
 s->mode=0;s->spawn=0;s->fast=1;s->research=0;s->music=1;
 s->reputation=50;s->angry=0;s->eventWait=180;s->outage=0;
 s->eventNotice=0;s->eventNoticeTime=0;s->eventSeed=0x12345678u;s->nextTicket=1;
}

static int expected_read_size(int v){
 if(v==1)return (int)sizeof(SaveV1);
 if(v==2)return OLD_SIZE;
 if(v>=3&&v<=5)return LEGACY_SAVE_SIZE;
 if(v==6||v==7)return SAVE_V7_SIZE;
 return SAVE_SIZE;
}

static void build_fixture(int version){
 memset(&data,0,sizeof(data));
 if(version==1){
  SaveV1 *s=&data.v1;s->magic=MAGIC;s->version=1;s->money=1001;s->px=2;s->py=3;s->fast=1;
 }else if(version==2){
  SaveV2 *s=&data.v2;s->magic=MAGIC;s->version=2;s->money=1002;s->px=2;s->py=3;s->fast=1;s->music=1;
 }else if(version==3){
  SaveV3 *s=&data.v3;put_common(3);
  s->research=0;s->music=1;
 }else if(version==4){
  SaveV4 *s=&data.v4;put_common(4);
 }else if(version==5){
  SaveV5 *s=&data.v5;put_common(5);
 }else if(version==6){
  SaveV6 *s=&data.v6;put_common(6);
 }else if(version==7){
  SaveV7 *s=&data.v7;put_common(7);
 }else{
  put_common(version);
  data.v9.tech=0;data.v9.researchTime=0;
  if(version>=10){data.v10.researchMask=0;data.v10.researchProject=-1;}
  if(version>=11)data.v11.seenTips=17;
  if(version>=15)data.v15.earnedStars=2;
  if(version>=16){data.v16.emergencyTime=12;data.v16.emergencyStart=0;data.v16.emergencyResult=1;}
 }
 fixture_size=expected_read_size(version);
 data.v1.checksum=checksum(&data,fixture_size);
 memcpy(fixture,data.raw,(size_t)fixture_size);
}

static void assert_loaded_version(int version){
 int music=0;
 build_fixture(version);
 memset(&game,0,sizeof(game));
 save_init();
 assert(load_game(&music)==1);
 assert(game.money==1000+version);
 assert(game.px==2&&game.py==3);
 assert(game.fast==1);
 assert(music==1);
 assert(game.reputation==50);
 if(version<11)assert(game.seenTips==31);
 else assert(game.seenTips==17);
 if(version<12){
  /* Diagnosis confidence for legacy in-treatment patients is reconstructed;
     all other fixture patient slots are empty. */
  for(int i=0;i<MAX_PAT;i++)assert(game.pat[i].active==0);
 }
 if(version<15)assert(game.earnedStars==0);
 else assert(game.earnedStars==2);
 if(version<16)assert(game.emergencyTime==0);
 else assert(game.emergencyTime==12&&game.emergencyStart==0&&game.emergencyResult==1);
}

int main(void){
 for(int v=1;v<=16;v++){
  assert_loaded_version(v);
  printf("Save V%d binary migration: PASS\n",v);
 }
 build_fixture(16);
 fixture[fixture_size-1]^=0x5a;
 memset(&game,0,sizeof(game));
 int music=0;
 assert(load_game(&music)==0);
 puts("Corrupt checksum rejection: PASS");
 return 0;
}
