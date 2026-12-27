/* Perspective camera, flat-shaded boxes, GS Z-buffer. */
#include <math.h>
#include "gfx.h"
#include "render3d.h"

#define CAM_DIST 30.0f
#define CAM_FOCAL 750.0f
#define CAM_PITCH_SIN 0.6428f /* 40 degrees */
#define CAM_PITCH_COS 0.7660f
#define CENTER_X 320.0f

int camturn=0,camzoom=0;
static float angle=45.0f,cam_s=0.7071f,cam_c=0.7071f;
static float target_x=W*0.5f,target_y=H*0.5f,scale=1.0f,center_y=185.0f;
static float pan_x=0.0f,pan_y=0.0f;
static float patientVisualX[MAX_PAT],patientVisualY[MAX_PAT];
static unsigned char patientVisualActive[MAX_PAT],patientWalkClock[MAX_PAT];
static unsigned char patientStride[MAX_PAT];
void patient_visual_update(void){
 for(int i=0;i<MAX_PAT;i++){
  const Patient *p=&game.pat[i];
  if(!p->active){patientVisualActive[i]=0;patientStride[i]=0;patientWalkClock[i]=0;continue;}
  float tx=p->x+.5f,ty=p->y+.5f;
  if(!patientVisualActive[i]){
   patientVisualX[i]=tx;patientVisualY[i]=ty;patientVisualActive[i]=1;
   patientStride[i]=0;patientWalkClock[i]=0;continue;
  }
  float dx=tx-patientVisualX[i],dy=ty-patientVisualY[i];
  if(dx>1.25f||dx< -1.25f||dy>1.25f||dy< -1.25f){
   patientVisualX[i]=tx;patientVisualY[i]=ty;patientStride[i]=0;
  }else{
   float distance=dx*dx+dy*dy;
   if(distance>.0004f){
    patientVisualX[i]+=dx*.22f;patientVisualY[i]+=dy*.22f;
    patientWalkClock[i]++;
    patientStride[i]=(patientWalkClock[i]/3)&3;
   }else{
    patientVisualX[i]=tx;patientVisualY[i]=ty;
    patientStride[i]=0;patientWalkClock[i]=0;
   }
  }
 }
}
int patient_walk_phase(int slot){return slot>=0&&slot<MAX_PAT?patientStride[slot]:0;}
/* Continuous orbit target avoids wraparound and reversals at 0/360. */
static float orbit_target=45.0f,pan_vx=0.0f,pan_vy=0.0f,pan_ix=0.0f,pan_iy=0.0f;
static float clampf(float v,float lo,float hi){return v<lo?lo:v>hi?hi:v;}
void camera_rotate(int direction){
 if(!direction)return;
 camturn=(camturn+(direction>0?1:3))%4;
 orbit_target+=direction>0?90.0f:-90.0f;
 /* Keep angles bounded without changing the remaining turn. */
 if(orbit_target>=405.0f){orbit_target-=360.0f;angle-=360.0f;}
 if(orbit_target< -315.0f){orbit_target+=360.0f;angle+=360.0f;}
}
int camera_cursor_turn(void){
 int turn=(int)floorf((angle-45.0f)/90.0f+0.5f);
 return (turn%4+4)%4;
}
void camera_cursor_moved(void){
 Point p=project(game.px+0.5f,game.py+0.5f,0);
 if(p.x<55||p.x>585||p.y<65||p.y>385){
  float ax=camzoom?game.px+0.5f:W*0.5f;
  float ay=camzoom?game.py+0.5f:H*0.5f;
  pan_x=game.px+0.5f-ax;pan_y=game.py+0.5f-ay;
  pan_vx=pan_vy=0;
 }
}
void camera_zoom(void){
 camzoom=(camzoom+1)%ZOOM_LEVELS;
 /* Return to the overview without carrying an old pan offset. */
 if(camzoom==0){pan_x=0;pan_y=0;pan_vx=pan_vy=0;}
}
void camera_pan(int sx,int sy){
 /* Normalize diagonals; input is in screen space, not world axes. */
 float k=(sx&&sy)?0.7071f:1.0f;
 pan_ix=sx*k;pan_iy=sy*k;
}
static float ease(float from,float to,float rate){return from+(to-from)*rate;}
void camera_update(void){
 static const float zooms[ZOOM_LEVELS]={1.0f,1.30f,1.65f,2.05f};
 angle=ease(angle,orbit_target,0.105f);
 if(fabsf(orbit_target-angle)<0.025f)angle=orbit_target;
 float r=angle*0.0174533f;
 cam_s=sinf(r);cam_c=cosf(r);
 /* Velocity in screen space gives a short, soft stop. */
 pan_vx=ease(pan_vx,pan_ix,0.22f);pan_vy=ease(pan_vy,pan_iy,0.22f);
 if(fabsf(pan_vx)<0.002f)pan_vx=0;
 if(fabsf(pan_vy)<0.002f)pan_vy=0;
 float speed=0.105f/scale;
 float u=pan_vx*speed,v=pan_vy*speed/CAM_PITCH_SIN;
 pan_x+=u*cam_c+v*cam_s;
 pan_y+=-u*cam_s+v*cam_c;
 float anchor_x=camzoom?game.px+0.5f:W*0.5f;
 float anchor_y=camzoom?game.py+0.5f:H*0.5f;
 /* Clamp the actual focus, not just the offset, at map boundaries. */
 pan_x=clampf(pan_x,0.5f-anchor_x,W-0.5f-anchor_x);
 pan_y=clampf(pan_y,0.5f-anchor_y,H-0.5f-anchor_y);
 target_x=ease(target_x,anchor_x+pan_x,0.18f);
 target_y=ease(target_y,anchor_y+pan_y,0.18f);
 scale=ease(scale,zooms[camzoom],0.14f);
 center_y=ease(center_y,camzoom?215.0f:185.0f,0.14f);
}
/* World: x = tile column, y = tile row, h = height. One tile = 1 unit. */
Point project(float x,float y,float h){
 float wx=x-target_x,wy=y-target_y;
 float u=wx*cam_c-wy*cam_s,v=wx*cam_s+wy*cam_c;
 float d=CAM_DIST-v*CAM_PITCH_COS-h*CAM_PITCH_SIN;
 float f=CAM_FOCAL*scale;
 Point p;
 p.x=CENTER_X+f*u/d;
 p.y=center_y+f*(v*CAM_PITCH_SIN-h*CAM_PITCH_COS)/d;
 p.z=(int)(600000.0f/d); /* larger = nearer */
 return p;
}
/* Generous margin: anything outside is skipped, which also keeps vertices
 * inside the GS coordinate range when zoomed in. */
int on_screen(Point p){return p.x>-160&&p.x<800&&p.y>-120&&p.y<570;}
static int visible(float x,float y){return on_screen(project(x,y,0));}

static int in_range(Point p){return p.x>-1500&&p.x<2100&&p.y>-1500&&p.y<1900;}
/* Skips faces turned away from the camera (counter-clockwise on screen). */
static void face(GSGLOBAL *g,Point a,Point b,Point c,Point d,u64 k){
 if((c.x-a.x)*(d.y-b.y)-(c.y-a.y)*(d.x-b.x)<=0)return;
 if(!in_range(a)||!in_range(b)||!in_range(c)||!in_range(d))return;
 gsKit_prim_triangle_3d(g,a.x,a.y,a.z,b.x,b.y,b.z,c.x,c.y,c.z,k);
 gsKit_prim_triangle_3d(g,a.x,a.y,a.z,c.x,c.y,c.z,d.x,d.y,d.z,k);
}
static u64 shade(int r,int gr,int b,int pct){return col(r*pct/100,gr*pct/100,b*pct/100);}
static void slab(GSGLOBAL *g,float x0,float y0,float x1,float y1,float h,u64 k){
 face(g,project(x0,y0,h),project(x1,y0,h),project(x1,y1,h),project(x0,y1,h),k);
}
/* Box between heights h0..h1: top and the sides that face the camera. */
static void box(GSGLOBAL *g,float x0,float y0,float x1,float y1,float h0,float h1,int r,int gr,int b){
 slab(g,x0,y0,x1,y1,h1,shade(r,gr,b,100));
 Point t[4]={project(x0,y0,h1),project(x1,y0,h1),project(x1,y1,h1),project(x0,y1,h1)};
 Point l[4]={project(x0,y0,h0),project(x1,y0,h0),project(x1,y1,h0),project(x0,y1,h0)};
 static const int light[4]={62,78,86,70}; /* -y, +x, +y, -x */
 for(int i=0;i<4;i++){
  int j=(i+1)%4;
  face(g,l[i],l[j],t[j],t[i],shade(r,gr,b,light[i]));
 }
}
/* Walls on the far sides are tall, near ones are cut away to show the inside. */
static void walls(GSGLOBAL *g,float x,float y,int r,int gr,int b){
 const float a=0.04f,z=0.96f,t=0.07f;
 float north=cam_c>0?0.75f:0.14f,south=cam_c>0?0.14f:0.75f;
 float west=cam_s>0?0.75f:0.14f,east=cam_s>0?0.14f:0.75f;
 box(g,x+a,y+a,x+z,y+a+t,0,north,r,gr,b);
 box(g,x+a,y+z-t,x+z,y+z,0,south,r,gr,b);
 box(g,x+a,y+a+t,x+a+t,y+z-t,0,west,r,gr,b);
 box(g,x+z-t,y+a+t,x+z,y+z-t,0,east,r,gr,b);
}
static void floor_tile(GSGLOBAL *g,int x,int y,int r,int gr,int b){
 slab(g,x,y,x+1,y+1,0,shade(r,gr,b,(x+y)&1?92:100));
}
static void room(GSGLOBAL *g,int x,int y,int t){
 if(t==1){ /* reception: desk and monitor */
  floor_tile(g,x,y,157,221,199);
  walls(g,x,y,80,177,157);
  box(g,x+.22f,y+.48f,x+.78f,y+.68f,0,.28f,170,112,72);
  box(g,x+.40f,y+.52f,x+.60f,y+.58f,.28f,.48f,55,80,95);
 }else if(t==2){ /* clinic: exam table and cabinet */
  floor_tile(g,x,y,178,208,247);
  walls(g,x,y,104,148,216);
  box(g,x+.34f,y+.26f,x+.66f,y+.76f,0,.22f,95,130,145);
  box(g,x+.32f,y+.24f,x+.68f,y+.78f,.22f,.29f,225,240,235);
  box(g,x+.36f,y+.27f,x+.64f,y+.40f,.29f,.35f,130,205,200);
  box(g,x+.72f,y+.14f,x+.88f,y+.34f,0,.55f,235,235,225);
 }else if(t==3){ /* ward: bed, blanket, pillow, headboard */
  floor_tile(g,x,y,255,221,166);
  walls(g,x,y,229,163,84);
  box(g,x+.28f,y+.20f,x+.72f,y+.80f,0,.20f,110,125,140);
  box(g,x+.30f,y+.40f,x+.70f,y+.79f,.20f,.28f,100,165,225);
  box(g,x+.33f,y+.23f,x+.67f,y+.37f,.20f,.29f,245,245,225);
  box(g,x+.28f,y+.15f,x+.72f,y+.20f,0,.45f,140,95,65);
 }else if(t==4){ /* Staff lounge: passable, with sofa and coffee table */
  floor_tile(g,x,y,225,194,224);
  box(g,x+.12f,y+.12f,x+.85f,y+.38f,0,.18f,170,105,175);
  box(g,x+.12f,y+.12f,x+.85f,y+.20f,.18f,.38f,205,140,200);
  box(g,x+.32f,y+.56f,x+.68f,y+.78f,0,.16f,230,175,115);
 }else{ /* corridor floor */
  floor_tile(g,x,y,125,145,155);
  if(game.dirt[y][x]>0){int d=game.dirt[y][x];box(g,x+.35f,y+.36f,x+.65f,y+.64f,.008f,.018f,105-d/3,82-d/4,55);}
  return;
 }
 /* Quirky treatment-room animation, driven by the patient's illness. */
 for(int i=0;i<MAX_PAT;i++)if(t==3&&game.pat[i].active&&game.pat[i].stage==2&&game.pat[i].x==x&&game.pat[i].y==y){
  int d=game.pat[i].disease,phase=(game.tick/3)&1;
  if(d==DISEASE_BOUNCY){float lift=phase?.16f:.03f;box(g,x+.42f,y+.42f,x+.58f,y+.58f,.42f+lift,.49f+lift,255,195,65);}
  else if(d==DISEASE_MODERATE){box(g,x+.28f,y+.18f,x+.34f,y+.62f,.50f,.63f,245,195,65);box(g,x+.66f,y+.18f,x+.72f,y+.62f,.50f,.63f,245,195,65);}
  else if(d==DISEASE_COMPLEX){box(g,x+.18f,y+.18f,x+.28f,y+.28f,.48f,.56f,60,225,235);box(g,x+.70f,y+.22f,x+.80f,y+.32f,.48f,.56f,60,225,235);}
  else if(d==DISEASE_CRITICAL){box(g,x+.43f,y+.10f,x+.57f,y+.22f,.68f,.78f,phase?255:180,45,55);}
  else if(d==DISEASE_WARD_ONLY){float lift=phase?.10f:0.0f;box(g,x+.43f,y+.18f,x+.57f,y+.32f,.60f+lift,.70f+lift,255,225,115);}
  else {box(g,x+.43f,y+.18f,x+.57f,y+.32f,.55f,.62f,95,220,165);}
  break;
 }
 /* Simple readable room signs. */
 {Point sign=project(x+.5f,y+.08f,1.10f);const char *roomSign=t==1?"TRIAGE":t==2?"DIAG":"TREAT";label(g,sign.x-10,sign.y-13,roomSign,1,Z_OVERLAY+3,col(255,245,205));}
 /* one gold marker per upgrade, on the corner posts */
 static const float corner[MAX_LEVEL][2]={{.02f,.02f},{.86f,.02f}};
 for(int i=0;i<game.level[t-1];i++)
  box(g,x+corner[i][0],y+corner[i][1],x+corner[i][0]+.12f,y+corner[i][1]+.12f,.75f,.88f,255,205,50);
}
static void rim(GSGLOBAL *g,float x0,float y0,float x1,float y1){
 if(visible((x0+x1)*0.5f,(y0+y1)*0.5f))box(g,x0,y0,x1,y1,-.6f,0,95,145,105);
}
/* People, centred on (x,y). role: 0 patient, 1 doctor, 2 nurse.
 * stride swaps which foot is forward; they face +y. */
static void actor(GSGLOBAL *g,float x,float y,int role,int stride,int disease,int mood){
 if(!visible(x,y))return;
 int r=role==1?240:role==2?75:80;
 int gr=role==1?245:role==2?190:195;
 int b=role==1?240:role==2?180:role==3?65:140;
 if(role==3){r=225;gr=190;b=65;}
 if(role==0){
  switch(disease){
   case DISEASE_MODERATE:r=85;gr=155;b=235;break;
   case DISEASE_COMPLEX:r=175;gr=115;b=225;break;
   case DISEASE_CRITICAL:r=235;gr=85;b=85;break;
   case DISEASE_BOUNCY:r=245;gr=175;b=55;break;
   case DISEASE_WARD_ONLY:r=75;gr=205;b=205;break;
   default:r=80;gr=195;b=140;break;
  }
 }
 int phase=(stride&1)?1:-1;float step=phase*(role==0&&disease==DISEASE_BOUNCY?.095f:.055f);float bob=(stride&2)?.025f:0.0f;if(role==0&&disease==DISEASE_BOUNCY)bob+=.025f;
 int variant=((int)(x*7)+(int)(y*11)+role*3)&3;
 box(g,x-.075f,y-.04f+step,x-.012f,y+.04f+step,.02f,.20f,47,61,76);
 box(g,x+.012f,y-.04f-step,x+.075f,y+.04f-step,.02f,.20f,47,61,76);
 box(g,x-.095f,y-.055f,x+.095f,y+.055f,.20f+bob,.43f+bob,r,gr,b);
 float armLow=.23f,armHigh=.42f;
 if(role==0&&mood==1){armLow=.30f;armHigh=.50f;}
 if(role==0&&mood>=2){armLow=.16f;armHigh=.48f;}
 if(role==0&&disease==DISEASE_BOUNCY){armLow=.34f;armHigh=.52f;}
 if(role==0&&disease==DISEASE_WARD_ONLY){armLow=.18f;armHigh=.34f;}
 box(g,x-.14f,y-.035f-step,x-.095f,y+.035f-step,armLow,armHigh,r,gr,b);
 box(g,x+.095f,y-.035f+step,x+.14f,y+.035f+step,armLow,armHigh,r,gr,b);
 box(g,x-.085f,y-.075f,x+.085f,y+.075f,.43f+bob,.59f+bob,variant==0?238:variant==1?190:variant==2?216:247,variant==0?188:variant==1?139:variant==2?161:205,variant==0?148:variant==1?103:variant==2?119:169);
 int hairR=variant==0?48:variant==1?75:variant==2?95:62;
 int hairG=variant==0?38:variant==1?52:variant==2?65:47;
 int hairB=variant==2?78:43;
 box(g,x-.092f,y-.083f,x+.092f,y+.045f,.59f+bob,.64f+bob,hairR,hairG,hairB);
 /* Small facial marks on the forward side, and a contrasting collar. */
 box(g,x-.053f,y+.075f,x-.032f,y+.084f,.515f+bob,.538f+bob,55,48,60);
 box(g,x+.032f,y+.075f,x+.053f,y+.084f,.515f+bob,.538f+bob,55,48,60);
 box(g,x-.025f,y+.075f,x+.025f,y+.084f,.463f+bob,.474f+bob,mood>=2?130:185,85,85);
 if(role!=0)box(g,x-.055f,y+.055f,x+.055f,y+.068f,.39f+bob,.43f+bob,245,225,170);
 if(role==0&&variant==1)box(g,x-.095f,y-.055f,x+.095f,y-.025f,.27f,.31f,235,205,155);
 if(role==1)box(g,x-.018f,y+.055f,x+.018f,y+.07f,.24f,.42f,65,145,170);
 if(role==2)box(g,x-.06f,y-.05f,x+.06f,y+.03f,.64f,.69f,245,250,245);
 if(role==0&&disease==DISEASE_COMPLEX){box(g,x-.075f,y-.045f,x-.025f,y+.005f,.30f,.36f,35,45,65);box(g,x+.025f,y-.015f,x+.075f,y+.035f,.34f,.40f,80,220,235);box(g,x-.035f,y+.025f,x+.015f,y+.065f,.26f,.32f,245,210,75);}
 if(role==0&&disease==DISEASE_CRITICAL){box(g,x-.045f,y-.035f,x+.045f,y+.035f,.66f,.72f,235,45,55);box(g,x-.025f,y-.015f,x+.025f,y+.015f,.72f,.77f,255,235,180);}
 if(role==0&&disease==DISEASE_WARD_ONLY){float lift=(game.tick&1)?.035f:0.0f;box(g,x-.045f,y-.045f,x+.045f,y+.045f,.66f+lift,.73f+lift,245,220,95);box(g,x-.018f,y-.018f,x+.018f,y+.018f,.73f+lift,.78f+lift,255,250,205);}
 if(role==0&&disease==DISEASE_BOUNCY)box(g,x-.035f,y-.025f,x+.035f,y+.025f,.65f,.69f,255,225,105);
 if(role==0&&disease==DISEASE_MODERATE){box(g,x-.065f,y-.04f,x-.018f,y+.005f,.60f,.63f,65,45,35);box(g,x+.018f,y-.005f,x+.065f,y+.04f,.60f,.63f,65,45,35);}
 if(role==0&&disease==DISEASE_ROUTINE){box(g,x-.015f,y-.04f,x+.015f,y+.005f,.65f,.69f,90,235,145);box(g,x-.035f,y-.005f,x+.005f,y+.025f,.65f,.69f,90,235,145);}
}
void patient_pos(int slot,float *x,float *y){
 if(slot<0||slot>=MAX_PAT){*x=0.0f;*y=0.0f;return;}
 if(patientVisualActive[slot]){*x=patientVisualX[slot];*y=patientVisualY[slot];}
 else{*x=game.pat[slot].x+.5f;*y=game.pat[slot].y+.5f;}
}
static void world_number(GSGLOBAL *g,int x,int y,int value,int size,int z,u64 color){
 char digits[4];int n=0;if(value<0)value=0;do{digits[n++]='0'+value%10;value/=10;}while(value&&n<3);for(int i=0;i<n/2;i++){char t=digits[i];digits[i]=digits[n-1-i];digits[n-1-i]=t;}digits[n]=0;label(g,x,y,digits,size,z,color);
}
static int patient_work_estimate(const Patient *p){
 int room=game_disease_room(p->disease);
 int nurse=room==3;
 int skill=game_average_skill(nurse),fatigue=game_average_fatigue(nurse);
 int work=game_disease_base_time(p->disease)+(p->severity-1)*2;
 work-=game.level[room-1]+skill/25;work+=fatigue/30;
 return work<2?2:work;
}
static void patient_feedback(GSGLOBAL *g,int slot,float x,float y){
 const Patient *p=&game.pat[slot];Point s=project(x,y,1.02f);
 static const char *marks[DISEASES]={"R","M","C","!","B","W"};
 static const int colors[DISEASES][3]={{80,195,140},{85,155,235},{175,115,225},{235,85,85},{245,175,55},{75,205,205}};
 int d=p->disease<0||p->disease>=DISEASES?0:p->disease;
 gsKit_prim_sprite(g,s.x-4,s.y-21,s.x+5,s.y-12,Z_OVERLAY,col(colors[d][0],colors[d][1],colors[d][2]));
 label(g,s.x-2,s.y-20,marks[d],1,Z_OVERLAY+1,col(25,35,45));
 if(game.tick%45<22){const char *bark=game_patient_bark(slot);if(bark&&*bark){gsKit_prim_sprite(g,s.x-17,s.y-34,s.x+20,s.y-25,Z_OVERLAY+3,col(245,248,235));label(g,s.x-13,s.y-32,bark,1,Z_OVERLAY+4,col(35,55,68));}}
 if(p->mood){u64 moodColor=p->mood==1?col(90,235,130):p->mood==2?col(255,175,55):col(245,65,65);
  gsKit_prim_sprite(g,s.x+8,s.y-23,s.x+19,s.y-12,Z_OVERLAY+2,moodColor);
  label(g,s.x+11,s.y-22,p->mood==1?"H":"!",1,Z_OVERLAY+3,col(30,35,40));
 }
 if(p->stage==1){
  u64 dxColor=p->diagnosisConfidence>=game_disease_diagnosis_threshold(p->disease)?col(115,225,245):col(90,175,245);
  label(g,s.x-18,s.y-49,"DX",1,Z_OVERLAY+4,dxColor);
  world_number(g,s.x-3,s.y-49,p->diagnosisConfidence,1,Z_OVERLAY+4,col(245,250,255));
  label(g,s.x+18,s.y-49,"%",1,Z_OVERLAY+4,dxColor);
  gsKit_prim_sprite(g,s.x-18,s.y-39,s.x+18,s.y-35,Z_OVERLAY+3,col(25,40,55));
  /* Completed diagnostic steps, shown separately from confidence. */
  int steps=game_disease_diagnosis_steps(p->disease);
  for(int k=0;k<steps&&k<4;k++){
   u64 c=k<p->diagnosisSteps?col(95,230,155):col(65,85,105);
   gsKit_prim_sprite(g,s.x-17+k*9,s.y-34,s.x-10+k*9,s.y-31,Z_OVERLAY+4,c);
  }
  int diagFill=p->diagnosisConfidence*34/100;if(diagFill>34)diagFill=34;
  if(diagFill>0)gsKit_prim_sprite(g,s.x-17,s.y-38,s.x-17+diagFill,s.y-36,Z_OVERLAY+4,dxColor);
 }
 if(p->stage==2){
  const char *status=game_patient_retry_ticks(slot)>0?"RETRY":p->diagnosisForced?(p->diagnosisConfidence<game_disease_diagnosis_threshold(p->disease)?"RISK":"FORCE"):"READY";
  u64 statusColor=(game_patient_retry_ticks(slot)>0||p->diagnosisForced)?col(255,175,65):col(95,230,155);
  label(g,s.x-18,s.y-49,status,1,Z_OVERLAY+4,statusColor);
  world_number(g,s.x+20,s.y-49,p->diagnosisConfidence,1,Z_OVERLAY+4,col(245,250,255));
 }
 if(p->stage==4){gsKit_prim_sprite(g,s.x-16,s.y-2,s.x+16,s.y+3,Z_OVERLAY+2,col(235,65,65));label(g,s.x-5,s.y-1,"ANGRY",1,Z_OVERLAY+3,col(255,245,230));}
 if(p->stage==2&&game_patient_treating(slot)){int total=patient_work_estimate(p),filled=p->wait*34/total;if(filled>34)filled=34;
  gsKit_prim_sprite(g,s.x-18,s.y,s.x+18,s.y+4,Z_OVERLAY,col(25,35,45));
  if(filled>0)gsKit_prim_sprite(g,s.x-17,s.y+1,s.x-17+filled,s.y+3,Z_OVERLAY+1,col(80,225,155));
 }
 if(p->queue){int room=game_queue_room(slot),rank=1,total=0;
  if(room>0)for(int j=0;j<MAX_PAT;j++){const Patient *q=&game.pat[j];if(q->active&&q->queue&&q->stage==p->stage&&game_queue_room(j)==room){total++;if(q->ticket>0&&q->ticket<p->ticket)rank++;}}
  if(total<1)total=1;
  gsKit_prim_sprite(g,s.x-15,s.y-13,s.x+16,s.y-4,Z_OVERLAY+1,col(35,55,68));
  label(g,s.x-13,s.y-12,"Q",2,Z_OVERLAY+2,col(255,215,90));world_number(g,s.x-5,s.y-12,rank,2,Z_OVERLAY+2,col(255,245,205));
  if(total>1){label(g,s.x+2,s.y-12,"/",2,Z_OVERLAY+2,col(255,245,205));world_number(g,s.x+8,s.y-12,total,2,Z_OVERLAY+2,col(255,245,205));}
 }
}
static void staff_and_patients(GSGLOBAL *g){
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  int t=game.tile[y][x],walk=(game.tick+x*3+y*5)&3;
  if(t==1 && game.nurses>0)actor(g,x+.5f,y+.35f,2,walk,-1,0);
  if(t==2 && game.doctors>0)actor(g,x+.21f,y+.55f,1,walk,-1,0);
  if(t==3 && game.nurses>0)actor(g,x+.21f,y+.55f,2,walk,-1,0);
 }
 for(int n=0;n<2;n++){
  StaffMember *staff=n?game.nurse_staff:game.doctor_staff;
  StaffExtra *extra=n?game.nurse_extra:game.doctor_extra;
  for(int i=0;i<MAX_STAFF;i++)if(staff[i].active&&staff[i].state==STAFF_RESTING&&extra[i].x>=0&&extra[i].x<W&&extra[i].y>=0&&extra[i].y<H)
   actor(g,extra[i].x+.5f,extra[i].y+.5f,n?2:1,(game.tick+i)&3,-1,0);
 }
 for(int j=0;j<MAX_JANITORS;j++)if(game.janitor[j].active)actor(g,game.janitor[j].x+.5f,game.janitor[j].y+.5f,3,(game.tick+j)&3,-1,0);
  for(int i=0;i<MAX_PAT;i++)if(game.pat[i].active){
  float x,y;
  patient_pos(i,&x,&y);
  /* Skip all character geometry and feedback when safely off screen. */
  if(!visible(x,y))continue;
  actor(g,x,y,0,patient_walk_phase(i),game.pat[i].disease,game.pat[i].mood);
  patient_feedback(g,i,x,y);
  switch(game.pat[i].disease){
   case DISEASE_MODERATE:box(g,x-.035f,y-.045f,x+.035f,y+.025f,.69f,.76f,85,155,235);break;
   case DISEASE_COMPLEX:box(g,x-.035f,y-.045f,x+.035f,y+.025f,.69f,.76f,175,115,225);break;
   case DISEASE_CRITICAL:box(g,x-.035f,y-.045f,x+.035f,y+.025f,.69f,.76f,235,85,85);break;
   case DISEASE_BOUNCY:box(g,x-.035f,y-.045f,x+.035f,y+.025f,.69f,.76f,245,175,55);break;
   case DISEASE_WARD_ONLY:box(g,x-.035f,y-.045f,x+.035f,y+.025f,.69f,.76f,75,205,205);break;
   default:box(g,x-.035f,y-.045f,x+.035f,y+.025f,.69f,.76f,80,195,140);break;
  }
  if(game.pat[i].queue)box(g,game.pat[i].x+.38f,game.pat[i].y+.38f,game.pat[i].x+.62f,game.pat[i].y+.62f,.02f,.10f,255,190,55);
  if(game.pat[i].vip)box(g,x-.06f,y-.05f,x+.06f,y+.05f,.70f,.78f,255,205,55);
 }
}
void world_draw(GSGLOBAL *g){
 for(int x=0;x<W;x++){rim(g,x,-.35f,x+1,0);rim(g,x,H,x+1,H+.35f);}
 for(int y=0;y<H;y++){rim(g,-.35f,y,0,y+1);rim(g,W,y,W+.35f,y+1);}
 rim(g,-.35f,-.35f,0,0);rim(g,W,-.35f,W+.35f,0);
 rim(g,-.35f,H,0,H+.35f);rim(g,W,H,W+.35f,H+.35f);
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  if(!visible(x+.5f,y+.5f))continue;
  if(game.tile[y][x]){
   room(g,x,y,game.tile[y][x]);
   if(game.tile[y][x]<=ROOM_TYPES){Point lv=project(x+.5f,y+.12f,1.02f);world_number(g,lv.x-3,lv.y,game.level[game.tile[y][x]-1]+1,2,Z_OVERLAY+3,col(255,225,95));}
   if(game.broken[y][x]){
    box(g,x+.20f,y+.20f,x+.80f,y+.28f,.72f,.82f,210,45,45);
    box(g,x+.46f,y+.08f,x+.54f,y+.42f,.72f,.82f,210,45,45);
   }
  }else{floor_tile(g,x,y,218,229,211);if(game.dirt[y][x]>0){int d=game.dirt[y][x];box(g,x+.35f,y+.36f,x+.65f,y+.64f,.008f,.018f,105-d/3,82-d/4,55);}}
 }
 /* selected build tile: subtle mode-tinted frame with a gentle pulse */
 int px=game.px,py=game.py,pulse=(game.tick&1)?100:75;
 int cr=game.mode==0?70:game.mode==1?80:game.mode==2?245:145;
 int cg=game.mode==0?225:game.mode==1?165:game.mode==2?190:175;
 int cb=game.mode==0?175:game.mode==1?245:game.mode==2?85:185;
 cr=cr*pulse/100;cg=cg*pulse/100;cb=cb*pulse/100;
 box(g,px,py,px+1,py+.055f,0,.09f,cr,cg,cb);box(g,px,py+.945f,px+1,py+1,0,.09f,cr,cg,cb);
 box(g,px,py+.055f,px+.055f,py+.945f,0,.09f,cr,cg,cb);box(g,px+.945f,py+.055f,px+1,py+.945f,0,.09f,cr,cg,cb);
 staff_and_patients(g);
 int gx,gy,life=game_ghost(&gx,&gy);
 if(life>0){
  Point q=project(gx+.5f,gy+.5f,.65f+(45-life)*.014f);
  if(on_screen(q)){
   gsKit_prim_sprite(g,q.x-7,q.y-7,q.x+7,q.y+5,Z_OVERLAY,col(205,235,250));
   gsKit_prim_sprite(g,q.x-5,q.y-10,q.x+5,q.y-6,Z_OVERLAY,col(225,245,255));
   gsKit_prim_sprite(g,q.x-4,q.y-5,q.x-2,q.y-2,Z_OVERLAY+1,col(70,90,115));
   gsKit_prim_sprite(g,q.x+2,q.y-5,q.x+4,q.y-2,Z_OVERLAY+1,col(70,90,115));
  }
 }
}
