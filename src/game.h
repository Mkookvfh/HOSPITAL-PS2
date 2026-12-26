#ifndef HOSPITAL_GAME_H
#define HOSPITAL_GAME_H
#include <tamtypes.h>
#include <gsKit.h>
#define W 16
#define H 12
#define MAX_PAT 12
typedef struct { int active,x,y,stage,wait,tx,ty; int disease,severity,patience,wealth,vip; int ticket; } Patient;
typedef struct {
 u32 magic,version,checksum;
 int money,doctors,nurses,treated,px,py,mode,spawn,fast;
 unsigned char tiles[H][W]; Patient patients[MAX_PAT]; unsigned char furniture[H][W]; int reputation,angry; unsigned char docFat[8],nurseFat[8],broken[H][W]; int levels[4],researchId,researchLeft;
 int eventWait,outage; unsigned int eventSeed;
} Save;
extern char padbuf[256];
extern unsigned char tile[H][W],furn[H][W];
extern int px,py,mode,money,staff,treated,paused,fast,frame,tick,spawn;
extern int heldFurniture,heldX,heldY;
extern u32 prev;
extern int viewRot,zoomLevel,worldDraw;
extern const float zoomScale[6];
extern float cameraX,cameraY,cameraZoom;
extern float cameraPanX,cameraPanY;
extern int doctors,nurses,menu,choice,notice,noticeTime,mcok;
extern int reputation,angry;
extern unsigned char docFat[8],nurseFat[8];
extern unsigned char broken[H][W];
extern int eventWait,outage,eventNotice,eventNoticeTime;
extern unsigned int eventSeed;
void eventmsg(int n);
int repairroom(int x,int y);
extern int levels[4],researchId,researchLeft;
extern const int researchCost[4],researchDuration[4];
int research_start(int id);
int avgfat(const unsigned char *,int);
extern const int cost[7];
extern Patient pat[MAX_PAT];
void msg(int n);
extern int bulldozePending;
int build_error(int x,int y,int m);
int demolish_error(int x,int y);
#endif
