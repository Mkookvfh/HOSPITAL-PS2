#include "game.h"
char padbuf[256] __attribute__((aligned(64)));
unsigned char tile[H][W],furn[H][W];
int px=5,py=5,mode=0,money=1500,staff=1,treated=0,paused=0,fast=0,frame=0,tick=0,spawn=0;
int heldFurniture=0,heldX=-1,heldY=-1;
u32 prev=0;
int viewRot=0,zoomLevel=1,worldDraw=0;
const float zoomScale[6]={0.75f,1.0f,1.5f,2.0f,3.0f,4.0f};
float cameraX=320.0f,cameraY=215.0f,cameraZoom=1.0f;
float cameraPanX=0.0f,cameraPanY=0.0f;
int doctors=1,nurses=1,menu=0,choice=0,notice=0,noticeTime=0,mcok=0;
const int cost[7]={100,250,350,25,60,100,120};
int reputation=50,angry=0;
Patient pat[MAX_PAT];
void msg(int n){notice=n;noticeTime=180;}

unsigned char docFat[8],nurseFat[8];
int avgfat(const unsigned char *a,int n){int sum=0;for(int i=0;i<n;i++)sum+=a[i];return n?sum/n:0;}

int levels[4]={0},researchId=-1,researchLeft=0;
const int researchCost[4]={250,300,350,400};
const int researchDuration[4]={100,125,150,175};
int research_start(int id){
 if(id<0||id>=4||researchId!=-1||levels[id]>=3)return 0;
 int price=researchCost[id]*(levels[id]+1);
 if(money<price)return 0;
 money-=price;researchId=id;researchLeft=researchDuration[id]*(levels[id]+1);return 1;
}
unsigned char broken[H][W];
int eventWait=180,outage=0,eventNotice=0,eventNoticeTime=0;
unsigned int eventSeed=987654321u;
void eventmsg(int n){eventNotice=n;eventNoticeTime=15;}
int repairroom(int x,int y){
 if(!broken[y][x])return 0;
 if(money<100){msg(11);return 1;}
 money-=100;broken[y][x]=0;eventmsg(9);return 1;
}
