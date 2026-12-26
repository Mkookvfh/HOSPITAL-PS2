#include <string.h>
#include "gfx.h"
#include "fx.h"
#include "game.h"
#include "render3d.h"

#define MAX_FX 48
typedef struct { float x,y,h; int life,amount,disease; } Particle;
static Particle fx[MAX_FX];
static int clock_=0;

void fx_reset(void){memset(fx,0,sizeof(fx));}
static Particle *spawn(float x,float y,float h,int life){
 for(int i=0;i<MAX_FX;i++)if(fx[i].life<=0){
  Particle p={x,y,h,life,0,0};
  fx[i]=p;
  return &fx[i];
 }
 return 0;
}
void fx_money(float x,float y,int amount){
 Particle *p=spawn(x,y,.9f,75);
 if(p)p->amount=amount;
}
void fx_update(void){
 clock_++;
 /* each sick patient puffs about twice a second, out of step */
 for(int i=0;i<MAX_PAT;i++){
  const Patient *s=&game.pat[i];
  if(!s->active || s->stage==3 || (clock_+i*11)%32)continue;
  float x,y;
  patient_pos(i,&x,&y);
  Particle *p=spawn(x+((clock_/32)&1?.06f:-.06f),y,.72f,36);
  if(p)p->disease=s->disease;
 }
 for(int i=0;i<MAX_FX;i++)if(fx[i].life>0){
  fx[i].life--;
  fx[i].h+=fx[i].amount?.009f:.006f;
 }
}
void fx_draw(GSGLOBAL *g){
 for(int i=0;i<MAX_FX;i++){
  const Particle *p=&fx[i];
  if(p->life<=0)continue;
  Point s=project(p->x,p->y,p->h);
  if(s.x<4||s.x>600||s.y<46||s.y>396)continue;
  if(p->amount){
   char text[8]={'+',0};
   int n=p->amount,digits=1;
   for(int t=n;t>=10;t/=10)digits++;
   if(digits>5)digits=5;
   for(int k=digits;k>0;k--){text[k]='0'+n%10;n/=10;}
   text[digits+1]=0;
   label(g,s.x-4*digits,s.y+1,text,2,Z_OVERLAY,col(20,40,30));
   label(g,s.x-4*digits-1,s.y,text,2,Z_OVERLAY+1,col(110,255,140));
  }else{
   u64 c=p->disease==0?col(225,240,245):p->disease==1?col(170,230,110):col(215,150,240);
   int size=p->life>18?6:p->life>8?4:3; /* shrinks as it rises */
   gsKit_prim_sprite(g,s.x-1,s.y-1,s.x+size+1,s.y+size+1,Z_OVERLAY-1,col(45,70,90));
   gsKit_prim_sprite(g,s.x,s.y,s.x+size,s.y+size,Z_OVERLAY,c);
  }
 }
}
