#include <string.h>
#include "gfx.h"
#include "fx.h"
#include "game.h"
#include "render3d.h"

#define MAX_FX 32 /* fixed pool keeps all effects allocation-free */
#define AMBIENT_FX_LIMIT 12 /* reserve capacity for cure and money feedback */
typedef struct { float x,y,h,vx,vy; int life,amount,disease,kind; } Particle;
static Particle fx[MAX_FX];
static int clock_=0;

void fx_reset(void){memset(fx,0,sizeof(fx));clock_=0;}
static Particle *spawn(float x,float y,float h,int life,int ambient){
 int limit=ambient?AMBIENT_FX_LIMIT:MAX_FX;
 for(int i=0;i<limit;i++)if(fx[i].life<=0){
  Particle p={x,y,h,0.0f,0.0f,life,0,0,0};
  fx[i]=p;
  return &fx[i];
 }
 return 0;
}
void fx_money(float x,float y,int amount){
 /* Reward text has priority over decorative particles, even at the cap. */
 Particle *p=spawn(x,y,.9f,75,0);
 if(!p){int victim=-1;for(int i=0;i<MAX_FX;i++)
  if(!fx[i].amount&&(victim<0||fx[i].life<fx[victim].life))victim=i;
  if(victim>=0){p=&fx[victim];memset(p,0,sizeof(*p));p->x=x;p->y=y;p->h=.9f;p->life=75;}
 }
 if(p)p->amount=amount;
}
void fx_cure(float x,float y,int disease){
 static const float vx[10]={-.055f,.055f,-.035f,.035f,0.0f,0.0f,-.065f,.065f,-.018f,.018f};
 static const float vy[10]={-.030f,-.030f,.040f,.040f,-.065f,.065f,.010f,.010f,-.075f,-.075f};
 for(int i=0;i<10;i++){
  Particle *p=spawn(x,y,.72f,30+(i%3)*7,0);if(!p)break;
  p->vx=vx[i];p->vy=vy[i];p->kind=1;p->disease=disease;
  /* Six different trajectories, with no random calls or new allocations. */
  switch(disease){
   case DISEASE_ROUTINE:p->vx*=.55f;p->vy*=.55f;break; /* tidy check */
   case DISEASE_MODERATE:p->vx*=1.35f;p->vy*=.65f;break; /* brow fan */
   case DISEASE_COMPLEX:p->vx=(i&1)?.035f:-.035f;p->vy=(i%3-1)*.025f;break;
   case DISEASE_CRITICAL:p->vx*=.75f;p->vy*=.75f;break; /* compact burst */
   case DISEASE_BOUNCY:p->vx*=1.25f;p->vy*=1.25f;break;
   case DISEASE_WARD_ONLY:p->vx*=.45f;p->vy*=.45f;p->h=.85f;break;
  }
 }
}
void fx_update(void){
 clock_++;
 /* each sick patient puffs about twice a second, out of step */
 for(int i=0;i<MAX_PAT;i++){
  const Patient *s=&game.pat[i];
  if(!s->active || s->stage==3 || (clock_+i*11)%32)continue;
  float x,y;
  patient_pos(i,&x,&y);
  Particle *p=spawn(x+((clock_/32)&1?.06f:-.06f),y,.72f,36,1);
  if(p)p->disease=s->disease;
 }
 /* A nurse actively treating a patient produces occasional mint sparkles.
    These use the reserved non-ambient portion of the fixed pool. */
 for(int i=0;i<MAX_PAT;i++){
  const Patient *p=&game.pat[i];
  if(!p->active||p->stage!=2||!game_patient_treating(i)||(clock_+i*5)%8)continue;
  float x,y;patient_pos(i,&x,&y);
  Particle *spark=spawn(x+(((clock_+i)&1)?.10f:-.10f),y,.76f,16,0);
  if(spark){spark->vx=(((clock_+i)&1)?.009f:-.009f);spark->vy=-.004f;spark->kind=2;spark->disease=p->disease;}
 }
 for(int i=0;i<MAX_FX;i++)if(fx[i].life>0){
  fx[i].life--;
  fx[i].x+=fx[i].vx;fx[i].y+=fx[i].vy;
  fx[i].h+=fx[i].amount?.009f:fx[i].kind==1&&fx[i].disease==DISEASE_BOUNCY?((fx[i].life&4)?.018f:.003f):fx[i].kind?.012f:.006f;
  if(fx[i].kind){fx[i].vx*=.94f;fx[i].vy*=.94f;}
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
   static const int diseaseColor[DISEASES][3]={{225,240,245},{85,155,235},{175,115,225},{235,85,85},{245,175,55},{75,205,205}};
   int d=p->disease<0||p->disease>=DISEASES?0:p->disease;
   if(p->kind){
    /* Four-point pixel star: bright centre, vertical and horizontal rays. */
    int size=p->life>22?5:p->life>12?4:3;
    static const int confetti[4][3]={{255,210,95},{255,145,160},{115,225,195},{145,185,255}};
    int ci=(i+p->disease+8)&3;
    u64 glow=p->kind==1?col(confetti[ci][0],confetti[ci][1],confetti[ci][2]):col(135,245,220);
    if(p->kind==1){
     static const int cureColor[DISEASES][3]={{110,245,155},{95,195,255},{190,135,255},{255,195,95},{255,165,65},{110,240,235}};
     glow=col(cureColor[d][0],cureColor[d][1],cureColor[d][2]);
    }
    gsKit_prim_sprite(g,s.x-1,s.y-1,s.x+size+1,s.y+size+1,Z_OVERLAY-1,col(65,85,95));
    gsKit_prim_sprite(g,s.x+size/2,s.y-2,s.x+size/2+2,s.y+size+2,Z_OVERLAY,glow);
    if(p->kind==1&&(i&1)){
     /* Little paper confetti rectangles mixed with starbursts. */
     gsKit_prim_sprite(g,s.x-1,s.y,s.x+size+1,s.y+size-1,Z_OVERLAY,glow);
    }else{
     gsKit_prim_sprite(g,s.x-2,s.y+size/2,s.x+size+2,s.y+size/2+2,Z_OVERLAY,glow);
    }
    gsKit_prim_sprite(g,s.x,s.y,s.x+size,s.y+size,Z_OVERLAY+1,col(255,250,220));
   }else{
    u64 c=col(diseaseColor[d][0],diseaseColor[d][1],diseaseColor[d][2]);
    int size=p->life>18?6:p->life>8?4:3;
    gsKit_prim_sprite(g,s.x-1,s.y-1,s.x+size+1,s.y+size+1,Z_OVERLAY-1,col(45,70,90));
    gsKit_prim_sprite(g,s.x,s.y,s.x+size,s.y+size,Z_OVERLAY,c);
   }
  }
 }
}
