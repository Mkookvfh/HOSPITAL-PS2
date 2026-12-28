/* Perspective camera, flat-shaded boxes, GS Z-buffer. */
#include <math.h>
#include "gfx.h"
#include "render3d.h"
#include "map.h"
#include "ui.h"
#include "room_assets.h"

#define CAM_DIST 30.0f
#define CAM_FOCAL 750.0f
#define CAM_PITCH_SIN 0.6428f /* 40 degrees */
#define CAM_PITCH_COS 0.7660f
#define CENTER_X 320.0f

int camzoom=0;
static float angle=45.0f,cam_s=0.7071f,cam_c=0.7071f;
static float target_x=W*0.5f,target_y=H*0.5f,scale=1.0f,center_y=185.0f;
static float pan_x=W*.5f,pan_y=H*.5f;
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
    patientStride[i]=1+((patientWalkClock[i]/3)&3);
   }else{
    patientVisualX[i]=tx;patientVisualY[i]=ty;
    patientStride[i]=0;patientWalkClock[i]=0;
   }
  }
 }
}
int patient_walk_phase(int slot){return slot>=0&&slot<MAX_PAT?patientStride[slot]:0;}
/* Camera motion is deliberately damped for long management sessions.
   Orbit uses a lower angular speed with a soft start/stop; pan stays in
   screen space and is reprojected through the live yaw every frame. */
static float orbit_velocity=0.0f;
static int orbit_input=0;
static int cursor_turn=0;
static float pan_vx=0.0f,pan_vy=0.0f,pan_ix=0.0f,pan_iy=0.0f;
static float clampf(float v,float lo,float hi){return v<lo?lo:v>hi?hi:v;}
static float ease(float from,float to,float rate){return from+(to-from)*rate;}
void camera_rotate(int direction){
 orbit_input=direction>0?1:direction<0?-1:0;
}
/* Grid cursor directions are cardinal, so keep their orientation stable with
   a small hysteresis band instead of flipping exactly at a 45-degree boundary. */
static void camera_update_cursor_turn(void){
 float offset=angle-(45.0f+90.0f*(float)cursor_turn);
 while(offset>180.0f)offset-=360.0f;
 while(offset< -180.0f)offset+=360.0f;
 while(offset>55.0f){cursor_turn=(cursor_turn+1)&3;offset-=90.0f;}
 while(offset< -55.0f){cursor_turn=(cursor_turn+3)&3;offset+=90.0f;}
}
int camera_cursor_turn(void){return cursor_turn;}
void camera_cursor_moved(void){
 Point p=project(game.px+0.5f,game.py+0.5f,0);
 /* At high magnification, keep the selected tile closer to the centre.
     * The margins tighten gradually so the camera follows the inspected
     * patient/room before it disappears beyond the viewport. */
  int margin_x=75+camzoom*14;
  int margin_y=75+camzoom*10;
  if(p.x<margin_x||p.x>640-margin_x||p.y<margin_y||p.y>448-margin_y){
  pan_x=clampf(game.px+0.5f,0.5f,W-0.5f);
  pan_y=clampf(game.py+0.5f,0.5f,H-0.5f);
  pan_ix=pan_iy=0.0f;
  pan_vx=pan_vy=0.0f;
 }
}
void camera_zoom(void){
 int old=camzoom;
 if(old<0||old>=ZOOM_LEVELS)old=camzoom=0;
 camzoom=(camzoom+1)%ZOOM_LEVELS;
 if(camzoom==0){pan_x=W*.5f;pan_y=H*.5f;}
 else if(old==0){pan_x=game.px+.5f;pan_y=game.py+.5f;}
 pan_ix=pan_iy=0.0f;
}
void camera_pan(int sx,int sy){
 if(sx>1)sx=1;if(sx< -1)sx=-1;
 if(sy>1)sy=1;if(sy< -1)sy=-1;
 /* Equal speed in every screen direction, including diagonals. */
 float k=(sx&&sy)?0.70710678f:1.0f;
 pan_ix=(float)sx*k;
 pan_iy=(float)sy*k;
}
void camera_update(void){
 static const float zooms[ZOOM_LEVELS]={1.0f,1.25f,1.55f,1.95f,2.35f};
 /* Smooth acceleration and braking. Reversing direction brakes first rather
    than snapping the orbit target through the camera's current angle. */
 float desired=(float)orbit_input*0.78f; /* about 47 degrees/second at 60 Hz */
 float response=desired==0.0f?0.22f:0.14f;
 if(desired*orbit_velocity<0.0f)response=0.32f;
 orbit_velocity=ease(orbit_velocity,desired,response);
 if(fabsf(orbit_velocity)<0.003f)orbit_velocity=0.0f;
 angle+=orbit_velocity;
 orbit_input=0; /* input is sampled per frame; a missed pad read means release */
 /* Keep the angle bounded without changing its direction or easing state. */
 if(angle>=405.0f)angle-=360.0f;
 if(angle< -315.0f)angle+=360.0f;
 camera_update_cursor_turn();
 float radians=angle*0.01745329252f;
 cam_s=sinf(radians);cam_c=cosf(radians);
 /* Pan input is screen-space. Convert it through the inverse of project()'s
    yaw/pitch basis so RIGHT and DOWN stay screen-right/down at every angle. */
 float input_x=pan_ix,input_y=pan_iy;
 pan_ix=pan_iy=0.0f; /* consume one frame of input; do not keep stale directions */
 /* Release and reversal brake a little faster than acceleration. This
    avoids a long slide after the player lets go of the D-pad. */
 float pan_response=(input_x==0.0f&&input_y==0.0f)?0.34f:0.20f;
 if(input_x*pan_vx<0.0f||input_y*pan_vy<0.0f)pan_response=0.38f;
 pan_vx=ease(pan_vx,input_x,pan_response);
 pan_vy=ease(pan_vy,input_y,pan_response);
 if(fabsf(pan_vx)<0.002f)pan_vx=0.0f;
 if(fabsf(pan_vy)<0.002f)pan_vy=0.0f;
 float speed=0.090f/scale;
 float screen_right=pan_vx*speed;
 float screen_down=pan_vy*speed/CAM_PITCH_SIN;
 pan_x=clampf(pan_x+screen_right*cam_c+screen_down*cam_s,0.5f,W-0.5f);
 pan_y=clampf(pan_y-screen_right*cam_s+screen_down*cam_c,0.5f,H-0.5f);
 target_x=ease(target_x,pan_x,0.18f);
 target_y=ease(target_y,pan_y,0.18f);
 if(camzoom<0||camzoom>=ZOOM_LEVELS)camzoom=0;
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
static void room_walls(GSGLOBAL *g,int x,int y,int r,int gr,int b){
 int ax,ay,t=game_room_anchor(x,y,&ax,&ay);
 if(!game_layout_big(x,y)){walls(g,x,y,r,gr,b);return;}
 if(x!=ax||y!=ay)return;
 float north=cam_c>0?.75f:.14f,south=cam_c>0?.14f:.75f;
 float west=cam_s>0?.75f:.14f,east=cam_s>0?.14f:.75f;
 for(int k=0;k<2;k++){
  if(game.door[ay][ax+k]!=1)box(g,ax+k,ay+.04f,ax+k+1,ay+.11f,0,north,r,gr,b);
  if(game.door[ay+1][ax+k]!=3)box(g,ax+k,ay+1.89f,ax+k+1,ay+1.96f,0,south,r,gr,b);
  if(game.door[ay+k][ax]!=4)box(g,ax+.04f,ay+k,ax+.11f,ay+k+1,0,west,r,gr,b);
  if(game.door[ay+k][ax+1]!=2)box(g,ax+1.89f,ay+k,ax+1.96f,ay+k+1,0,east,r,gr,b);
 }
}
static void interior_object(GSGLOBAL *g,int x,int y,int type,int rot,int roomType){
 /* Rotate local coordinates in quarter turns around the tile center. */
 #define OBJ(a,b,c,d,z,h,R,G,B) do { \
 float u=(a),v=(b),w=(c),q=(d); \
 for(int turn=0;turn<rot;turn++){float nu=1-q,nv=u,nw=1-v,nq=w;u=nu;v=nv;w=nw;q=nq;} \
 box(g,x+u,y+v,x+w,y+q,z,h,R,G,B); }while(0)
 if(type==1){
  OBJ(.24f,.16f,.76f,.84f,0,.20f,110,125,140);
  OBJ(.26f,.38f,.74f,.82f,.20f,.28f,100,165,225);
  OBJ(.29f,.20f,.71f,.36f,.20f,.30f,245,245,225);
  OBJ(.24f,.13f,.76f,.19f,0,.43f,140,95,65);
 }else if(type==2){
  OBJ(.30f,.30f,.70f,.70f,0,.20f,180,110,75);
  OBJ(.20f,.20f,.80f,.80f,.22f,.58f,70,170,100);
 }else if(type==3){
  OBJ(.15f,.25f,.85f,.70f,.15f,.25f,175,115,75);
  OBJ(.15f,.20f,.85f,.30f,.25f,.48f,195,140,95);
 }else if(type==4){
  OBJ(.32f,.32f,.68f,.68f,0,.08f,100,110,125);
  OBJ(.46f,.46f,.54f,.54f,.08f,.62f,120,130,145);
  OBJ(.27f,.27f,.73f,.73f,.62f,.78f,255,220,125);
 }
 #undef OBJ
}
/* Public wrapper used by the modular room-asset library. */
void render3d_box(GSGLOBAL *g,float x0,float y0,float x1,float y1,float h0,float h1,int r,int green,int b){
 box(g,x0,y0,x1,y1,h0,h1,r,green,b);
}
static void render_floor_tile(GSGLOBAL *g,int x,int y,int r,int gr,int b){
 slab(g,x,y,x+1,y+1,0,shade(r,gr,b,(x+y)&1?92:100));
}
static void room(GSGLOBAL *g,int x,int y,int t){
 if(game_layout_big(x,y)){
  int ax,ay,base=game_room_anchor(x,y,&ax,&ay);
  render_floor_tile(g,x,y,base==2?185:255,base==2?240:211,base==2?222:218);
  room_walls(g,x,y,base==2?105:250,base==2?204:158,base==2?184:165);
  interior_object(g,x,y,game.furniture[y][x],game.rotation[y][x],base);
  return;
 }

 if(t==1){ /* reception: desk and monitor */
  render_floor_tile(g,x,y,255,225,170);
  room_walls(g,x,y,255,174,118);
  box(g,x+.22f,y+.48f,x+.78f,y+.68f,0,.28f,170,112,72);
  box(g,x+.40f,y+.52f,x+.60f,y+.58f,.28f,.48f,55,80,95);
 }else if(t==2){ /* clinic: exam table and cabinet */
  render_floor_tile(g,x,y,185,240,222);
  room_walls(g,x,y,105,204,184);
  box(g,x+.34f,y+.26f,x+.66f,y+.76f,0,.22f,95,130,145);
  box(g,x+.32f,y+.24f,x+.68f,y+.78f,.22f,.29f,225,240,235);
  box(g,x+.36f,y+.27f,x+.64f,y+.40f,.29f,.35f,130,205,200);
  box(g,x+.72f,y+.14f,x+.88f,y+.34f,0,.55f,235,235,225);
 }else if(t==3){ /* ward: bed, blanket, pillow, headboard */
  render_floor_tile(g,x,y,255,211,218);
  room_walls(g,x,y,250,158,165);
  box(g,x+.28f,y+.20f,x+.72f,y+.80f,0,.20f,110,125,140);
  box(g,x+.30f,y+.40f,x+.70f,y+.79f,.20f,.28f,100,165,225);
  box(g,x+.33f,y+.23f,x+.67f,y+.37f,.20f,.29f,245,245,225);
  box(g,x+.28f,y+.15f,x+.72f,y+.20f,0,.45f,140,95,65);
 }else if(t==4){ /* Staff lounge: passable, with sofa and coffee table */
  render_floor_tile(g,x,y,255,231,177);
  box(g,x+.12f,y+.12f,x+.85f,y+.38f,0,.18f,170,105,175);
  box(g,x+.12f,y+.12f,x+.85f,y+.20f,.18f,.38f,205,140,200);
  box(g,x+.32f,y+.56f,x+.68f,y+.78f,0,.16f,230,175,115);
 }else if(t==5){ /* Decorative planter, passable floor tile */
  render_floor_tile(g,x,y,247,225,190);
  box(g,x+.28f,y+.20f,x+.62f,y+.48f,0,.18f,180,110,75);
  box(g,x+.40f,y+.30f,x+.49f,y+.39f,.18f,.42f,115,85,55);
  box(g,x+.22f,y+.16f,x+.69f,y+.53f,.34f,.58f,70,170,100);
  return;
 }else if(t==9||t==10){
  render_floor_tile(g,x,y,247,225,190);
  if(t==9){
   box(g,x+.18f,y+.25f,x+.82f,y+.65f,.14f,.24f,175,115,75);
   box(g,x+.18f,y+.23f,x+.82f,y+.32f,.24f,.48f,195,140,95);
   box(g,x+.22f,y+.30f,x+.30f,y+.60f,0,.15f,100,95,85);
   box(g,x+.70f,y+.30f,x+.78f,y+.60f,0,.15f,100,95,85);
  }else{
   box(g,x+.35f,y+.35f,x+.65f,y+.65f,0,.08f,100,110,125);
   box(g,x+.46f,y+.46f,x+.54f,y+.54f,.08f,.62f,120,130,145);
   box(g,x+.27f,y+.27f,x+.73f,y+.73f,.62f,.78f,255,220,125);
  }
  return;
 }else if(t>=6&&t<=8){
  int base=t-5;
  int ax,ay;
  if(game_room_anchor(x,y,&ax,&ay)&&x==ax+1&&y==ay+1&&(base==2||base==3)){
   room(g,x,y,base);return; /* second service station */
  }
  render_floor_tile(g,x,y,base==1?255:base==2?190:255,base==1?225:base==2?240:211,base==1?178:base==2?222:218);
  /* Additional furnishing on the extension tile. */
  game_room_anchor(x,y,&ax,&ay);
  if(x==ax+1&&y==ay){
   box(g,x+.18f,y+.18f,x+.78f,y+.45f,0,.32f,155,180,185);
   box(g,x+.25f,y+.20f,x+.68f,y+.40f,.32f,.42f,80,150,170);
  }else if(x==ax&&y==ay+1){
   box(g,x+.20f,y+.22f,x+.80f,y+.70f,0,.18f,135,175,190);
   box(g,x+.20f,y+.20f,x+.80f,y+.30f,.18f,.40f,170,205,215);
  }
  return;
 }else{ /* corridor floor */
  render_floor_tile(g,x,y,247,225,190);
  if(game.dirt[y][x]>0){int d=game.dirt[y][x];box(g,x+.35f,y+.36f,x+.65f,y+.64f,.008f,.018f,105-d/3,82-d/4,55);}
  return;
 }
 /* Original disease-specific treatment machines. They animate only while a nurse
    is actively treating the patient, so waiting queues stay visually calm. */
 for(int i=0;i<MAX_PAT;i++)if(t==3&&game.pat[i].active&&
  (game.pat[i].stage==3||(game.pat[i].stage==2&&game_patient_treating(i)))&&
  game.pat[i].x==x&&game.pat[i].y==y){
  /* The cure timer is already part of the simulation. No extra service time
     or reservation is introduced by this visual sequence. */
  int finished=game.pat[i].stage==3;
  int scene=finished?game.pat[i].wait:0;
  if(finished){
   /* The machine remains visible through the reveal, then powers down. */
   if(scene>=18)break;
  }
  /* Treatment starts with a power-up; retries have their own warning.
     All timing is derived from existing simulation state. */
  int starting=!finished&&game.pat[i].wait<2;
  int retry=!finished&&game_patient_retry_ticks(i)>0;
  int d=game.pat[i].disease,phase=finished?(scene<6?1:0):starting?1:((game.tick/3)&1);
  float pulse=phase?.045f:0.0f;
  box(g,x+.76f,y+.10f,x+.94f,y+.31f,0,.19f,80,105,125);
  box(g,x+.78f,y+.12f,x+.92f,y+.28f,.19f,.38f,205,225,230);
  if(d==DISEASE_BOUNCY){
   box(g,x+.81f,y+.14f,x+.89f,y+.22f,.38f,.49f+pulse,255,175,55);
   box(g,x+.83f,y+.16f,x+.87f,y+.20f,.49f+pulse,.55f+pulse,255,240,155);
   box(g,x+.80f,y+.23f,x+.90f,y+.25f,.40f,.44f,235,115,45);
  }else if(d==DISEASE_MODERATE){
   box(g,x+.81f,y+.12f,x+.89f,y+.18f,.38f,.49f,75,175,220);
   box(g,x+.83f,y+.18f,x+.87f,y+.22f,.49f,.55f,235,250,255);
   box(g,x+.82f,y+.10f,x+.88f,y+.12f,.46f,.52f,95,220,230);
   box(g,x+.84f,y+.23f,x+.86f,y+.29f,.39f,.47f+pulse,130,225,235);
  }else if(d==DISEASE_COMPLEX){
   box(g,x+.80f,y+.11f,x+.90f,y+.14f,.39f,.47f,145,105,225);
   box(g,x+.80f,y+.26f,x+.90f,y+.29f,.39f,.47f,145,105,225);
   box(g,x+.82f+(phase?.025f:0),y+.15f,x+.88f+(phase?.025f:0),y+.17f,.39f,.49f,75,235,245);
   box(g,x+.82f,y+.19f,x+.88f,y+.21f,.39f,.47f,245,205,95);
  }else if(d==DISEASE_CRITICAL){
   box(g,x+.82f,y+.12f,x+.88f,y+.24f,.39f,.51f,205,55,65);
   box(g,x+.80f,y+.16f,x+.90f,y+.20f,.49f,.53f,phase?255:120,65,70);
   box(g,x+.84f,y+.08f,x+.86f,y+.12f,.50f,.57f,255,230,145);
  }else if(d==DISEASE_WARD_ONLY){
   box(g,x+.80f,y+.12f,x+.90f,y+.22f,.39f,.49f,245,195,75);
   box(g,x+.82f,y+.14f,x+.88f,y+.20f,.49f,.55f,255,245,175);
   box(g,x+.79f,y+.16f,x+.91f,y+.18f,.55f,.57f,110,205,220);
   box(g,x+.84f,y+.23f,x+.86f,y+.30f,.39f,.46f+pulse,255,220,115);
  }else{
   box(g,x+.82f,y+.13f,x+.88f,y+.23f,.39f,.49f,100,215,160);
   box(g,x+.84f,y+.15f,x+.86f,y+.21f,.49f,.55f,245,250,220);
  }
  /* Four short, deterministic visual beats per machine. Only active during
     treatment; no RNG, allocations, timers or gameplay state are modified. */
  int beat=finished?(scene<6?2:scene<12?1:0):starting?0:(game.tick/3+i)%4;
  if(starting||retry){
   Point q=project(x+.85f,y+.20f,.88f);
   gsKit_prim_sprite(g,q.x-20,q.y-8,q.x+20,q.y+1,Z_OVERLAY+2,col(35,55,68));
   label(g,q.x-10,q.y-7,retry?"ซ้ำ":"เปิด",1,Z_OVERLAY+3,retry?col(255,165,75):col(125,245,165));
  }
  float rise=(float)(beat==0?0:beat==1?1:beat==2?2:1)*.035f;
  if(d==DISEASE_ROUTINE){
   /* A little green scan wand and rising check lights. */
   box(g,x+.77f,y+.33f,x+.93f,y+.37f,.36f+rise,.40f+rise,80,225,145);
   box(g,x+.80f,y+.33f,x+.84f,y+.37f,.42f+rise,.46f+rise,220,255,175);
  }else if(d==DISEASE_MODERATE){
   /* Fish-head rinse: alternating bubbles above the nozzle. */
   box(g,x+.76f,y+.32f,x+.82f,y+.38f,.43f+rise,.49f+rise,90,225,250);
   box(g,x+.88f,y+.32f,x+.93f,y+.37f,.50f-rise,.55f-rise,205,250,255);
  }else if(d==DISEASE_COMPLEX){
   /* Two pixel blocks trade places on the calibrator. */
   float shift=(beat&1)?.035f:0;
   box(g,x+.77f+shift,y+.33f,x+.82f+shift,y+.38f,.44f,.50f,180,120,245);
   box(g,x+.88f-shift,y+.33f,x+.93f-shift,y+.38f,.52f,.58f,90,230,245);
  }else if(d==DISEASE_CRITICAL){
   /* Warning beacon settles into a warm green pulse. */
   box(g,x+.80f,y+.32f,x+.90f,y+.38f,.50f,.58f+rise,
       beat<2?255:100,beat<2?95:225,beat<2?85:155);
  }else if(d==DISEASE_BOUNCY){
   /* Spring piston and a little bouncing orange cap. */
   box(g,x+.79f,y+.33f,x+.91f,y+.37f,.40f+rise,.44f+rise,255,180,65);
   box(g,x+.82f,y+.33f,x+.88f,y+.38f,.48f+rise,.53f+rise,255,235,130);
  }else if(d==DISEASE_WARD_ONLY){
   /* Bulb machine spins its two colored indicator paddles. */
   box(g,x+.77f,y+.33f,x+.82f,y+.38f,.43f+rise,.49f+rise,255,215,85);
   box(g,x+.88f,y+.33f,x+.93f,y+.38f,.50f-rise,.56f-rise,95,220,225);
  }
  break;
 }
 /* Distinctive wall accents for each room. */
 /* Small room-specific accents: a desk bell, diagnostic chart and ward pillow motif. */
 if(t==1){
  box(g,x+.25f,y+.51f,x+.34f,y+.60f,.28f,.32f,255,205,95);
 }else if(t==2){
  box(g,x+.73f,y+.15f,x+.86f,y+.29f,.55f,.59f,255,205,105);
 }else if(t==3){
  box(g,x+.34f,y+.50f,x+.66f,y+.55f,.28f,.30f,255,205,125);
 }
 if(t==1){
  box(g,x+.08f,y+.09f,x+.27f,y+.14f,.40f,.63f,255,235,165);
  box(g,x+.12f,y+.14f,x+.23f,y+.16f,.46f,.55f,245,105,85);
 }else if(t==2){
  box(g,x+.10f,y+.09f,x+.29f,y+.15f,.40f,.63f,245,250,220);
  box(g,x+.17f,y+.15f,x+.22f,y+.17f,.43f,.60f,75,175,185);
  box(g,x+.12f,y+.15f,x+.27f,y+.17f,.49f,.54f,75,175,185);
 }else if(t==3){
  box(g,x+.09f,y+.09f,x+.25f,y+.15f,.42f,.60f,255,232,155);
  box(g,x+.12f,y+.15f,x+.22f,y+.17f,.45f,.56f,245,150,90);
 }else if(t==4){
  box(g,x+.42f,y+.10f,x+.62f,y+.16f,.40f,.63f,255,245,205);
  box(g,x+.46f,y+.16f,x+.58f,y+.18f,.44f,.57f,235,145,85);
 }
 /* Simple readable room signs. */
 {Point sign=project(x+.5f,y+.08f,1.10f);const char *roomSign=t==1?"รับ":t==2?"ตรวจ":t==3?"รักษา":"พัก";
  gsKit_prim_sprite(g,sign.x-26,sign.y-18,sign.x+27,sign.y-2,Z_OVERLAY+2,t==1?col(45,145,110):t==2?col(55,120,185):col(190,125,45));
  label(g,sign.x-12,sign.y-13,roomSign,1,Z_OVERLAY+3,col(255,250,225));}
 /* Extra equipment makes upgraded diagnosis and treatment rooms distinct. */
 if(t==2||t==3){
  int lv=game.level[t-1];
  if(lv>=1){ /* monitor on a stand */
   box(g,x+.74f,y+.38f,x+.80f,y+.44f,0,.42f,110,130,145);
   box(g,x+.68f,y+.34f,x+.88f,y+.42f,.42f,.62f,55,80,100);
   box(g,x+.70f,y+.33f,x+.86f,y+.35f,.45f,.59f,85,230,185);
  }
  if(lv>=2){ /* overhead scanner arch */
   box(g,x+.20f,y+.48f,x+.27f,y+.57f,0,.75f,105,150,180);
   box(g,x+.73f,y+.48f,x+.80f,y+.57f,0,.75f,105,150,180);
   box(g,x+.20f,y+.48f,x+.80f,y+.57f,.70f,.80f,175,205,225);
   box(g,x+.38f,y+.48f,x+.62f,y+.57f,.67f,.70f,100,245,205);
  }
 }
 /* one gold marker per upgrade, on the corner posts */
 static const float corner[MAX_LEVEL][2]={{.02f,.02f},{.86f,.02f}};
 if(t<=ROOM_TYPES)for(int i=0;i<game.level[t-1];i++)
  box(g,x+corner[i][0],y+corner[i][1],x+corner[i][0]+.12f,y+corner[i][1]+.12f,.75f,.88f,255,205,50);
}
static void rim(GSGLOBAL *g,float x0,float y0,float x1,float y1){
 if(visible((x0+x1)*0.5f,(y0+y1)*0.5f))box(g,x0,y0,x1,y1,-.6f,0,95,145,105);
}
/* A low-cost articulated limb: rotate a narrow quad around its shoulder joint.
   The pivot and endpoint are evaluated in world-height space, then projected. */
static void actor_limb(GSGLOBAL *g,float x,float y,float shoulder,float angle,
                       float length,float width,int r,int gr,int b){
 float dx=sinf(angle),dh=cosf(angle);
 float px=cosf(angle)*width,ph=-sinf(angle)*width;
 Point a=project(x-px,y,shoulder-ph),bb=project(x+px,y,shoulder+ph);
 Point c=project(x+dx*length+px,y,shoulder+dh*length+ph);
 Point d=project(x+dx*length-px,y,shoulder+dh*length-ph);
 u64 k=col(r,gr,b);
 gsKit_prim_triangle_3d(g,a.x,a.y,a.z,bb.x,bb.y,bb.z,c.x,c.y,c.z,k);
 gsKit_prim_triangle_3d(g,a.x,a.y,a.z,c.x,c.y,c.z,d.x,d.y,d.z,k);
}
static void actor_arm(GSGLOBAL *g,float sx,float y,float shoulder,
                       float angle,float flex,float length,
                       int r,int gr,int b){
 float ex=sx+sinf(angle)*length*.52f;
 float eh=shoulder+cosf(angle)*length*.52f;
 actor_limb(g,sx,y,shoulder,angle,length*.55f,.026f,r,gr,b);
 actor_limb(g,ex,y,eh,angle+flex,length*.48f,.021f,r,gr,b);
 /* Small elbow joint hides the seam between upper and lower arm. */
 box(g,ex-.027f,y-.025f,ex+.027f,y+.025f,eh-.025f,eh+.025f,
     r>200?245:r,gr>200?205:gr,b>200?190:b);
}
static void actor_head_joint(GSGLOBAL *g,float x,float y,float h,float pitch,
                             int r,int gr,int b){
 /* Head pitch is a genuine depth/height rotation around the neck pivot. */
 float half=.072f,depth=.105f;
 float dy=sinf(pitch)*depth,dh=cosf(pitch)*depth;
 Point a=project(x-half,y-dy,h+dh);
 Point bb=project(x+half,y-dy,h+dh);
 Point c=project(x+half,y+dy,h-dh);
 Point d=project(x-half,y+dy,h-dh);
 u64 k=col(r,gr,b);
 gsKit_prim_triangle_3d(g,a.x,a.y,a.z,bb.x,bb.y,bb.z,c.x,c.y,c.z,k);
 gsKit_prim_triangle_3d(g,a.x,a.y,a.z,c.x,c.y,c.z,d.x,d.y,d.z,k);
}
/* People, centred on (x,y). role: 0 patient, 1 doctor, 2 nurse.
 * stride swaps which foot is forward; they face +y. */
static void actor(GSGLOBAL *g,float x,float y,int role,int stride,int disease,int mood,int pose,int identity){
 if(!visible(x,y))return;
 int r=role==1?255:role==2?85:80;
 int gr=role==1?239:role==2?200:195;
 int b=role==1?218:role==2?180:role==3?65:140;
 if(role==3){r=250;gr=182;b=75;}
 if(role==0){
  switch(disease){
   case DISEASE_MODERATE:r=75;gr=175;b=205;break;
   case DISEASE_COMPLEX:r=165;gr=112;b=220;break;
   case DISEASE_CRITICAL:r=245;gr=115;b=105;break;
   case DISEASE_BOUNCY:r=245;gr=175;b=55;break;
   case DISEASE_WARD_ONLY:r=75;gr=205;b=205;break;
   default:r=100;gr=205;b=150;break;
  }
 }
 int celebrate=role==0&&mood>=4;
 int curedLook=celebrate; /* disease props are removed after the reveal */
 int happy=role==0&&(mood==1||celebrate);
 int worried=role==0&&mood==2;
 int angry=role==0&&mood==3;
 int walking=stride!=0;
 int phase=(stride==1||stride==2)?1:-1;
 float step=walking?phase*.070f:0.0f;
 float armSwing=walking?phase*.065f:(((game.tick/14)&1)?.012f:-.012f);
 float sway=0.0f;
 if(role==0&&walking){
  if(disease==DISEASE_BOUNCY)sway=phase*.075f;
  else if(disease==DISEASE_MODERATE)sway=phase*.028f;
  else if(disease==DISEASE_COMPLEX)sway=phase*.045f;
  else if(disease==DISEASE_CRITICAL)sway=phase*.012f;
 }
 float bob=walking&&(stride==2||stride==4)?.028f:0.0f;
 if(role==0&&!curedLook&&disease==DISEASE_BOUNCY)bob+=((game.tick/3)&1)?.045f:0.0f;
 if(celebrate)bob+=((game.tick/3)&1)?.065f:0.0f;
 bob+=!walking&&!celebrate&&((game.tick/18+identity*3)&1)?.018f:0.0f;
 bob+=((game.tick/10+(int)(x*3)+(int)(y*5))&1)?.010f:0.0f;
 int variant=(identity*3+role)&3; /* stable while walking */
 /* Legs alternate; illness changes gait without changing movement rules. */
 box(g,x-.075f+sway,y-.04f+step,x-.012f+sway,y+.04f+step,.02f,.20f,47,61,76);
 box(g,x+.012f+sway,y-.04f-step,x+.075f+sway,y+.04f-step,.02f,.20f,47,61,76);
 box(g,x-.095f+sway,y-.055f,x+.095f+sway,y+.055f,.20f+bob,.43f+bob,r,gr,b);
 /* Warm shoes and a little collar make silhouettes easier to read. */
 box(g,x-.08f+sway,y-.035f+step,x-.012f+sway,y+.065f+step,.01f,.065f,95,68,65);
 box(g,x+.012f+sway,y-.035f-step,x+.08f+sway,y+.065f-step,.01f,.065f,95,68,65);
 box(g,x-.045f+sway,y+.055f,x+.045f+sway,y+.065f,.38f+bob,.43f+bob,255,225,175);
 /* Arms are separate articulated segments pivoting at the shoulders.
    Treatment reactions raise them; the cure pose lifts both arms to celebrate. */
 float leftAngle=2.45f,rightAngle=-2.45f;
 if(role!=0&&((game.tick/18+identity)&3)==0){leftAngle=2.15f;rightAngle=-2.15f;}
 if(role==0&&happy){leftAngle=1.15f;rightAngle=-1.15f;}
 if(role==0&&worried){leftAngle=1.75f;rightAngle=-1.75f;}
 if(role==0&&angry){leftAngle=2.05f;rightAngle=-2.05f;}
 if(role==0&&!curedLook&&disease==DISEASE_BOUNCY){leftAngle=1.35f;rightAngle=-1.35f;}
 if(role==0&&pose==1){
  int beat=(game.tick/4+identity)%4;
  leftAngle=beat==0?1.15f:beat==1?1.65f:beat==2?1.30f:1.85f;
  rightAngle=-leftAngle;
 }
 if(role==0&&pose==2){leftAngle=.72f;rightAngle=-.72f;}
 float elbowFlex=walking?.18f:0.0f;
 if(role==0&&pose==1)elbowFlex=.48f;
 if(role==0&&pose==2)elbowFlex=-.28f;
 if(role==0&&worried)elbowFlex=.35f;
 actor_arm(g,x-.105f+sway,y,.405f+bob,leftAngle,elbowFlex,.205f,r,gr,b);
 actor_arm(g,x+.105f+sway,y,.405f+bob,rightAngle,-elbowFlex,.205f,r,gr,b);
 box(g,x-.14f+sway,y-.025f,x-.095f+sway,y+.025f,.22f+bob,.27f+bob,245,190,145);
 box(g,x+.095f+sway,y-.025f,x+.14f+sway,y+.025f,.22f+bob,.27f+bob,245,190,145);
 /* Friendly rounded head, varied hair and skin tones. */
 box(g,x-.085f+sway,y-.075f,x+.085f+sway,y+.075f,.43f+bob,.59f+bob,
     variant==0?238:variant==1?190:variant==2?216:247,
     variant==0?188:variant==1?139:variant==2?161:205,
     variant==0?148:variant==1?103:variant==2?119:169);
 float headPitch=0.0f;
 if(role==0&&pose==1)headPitch=.34f;       /* tense reaction */
 else if(role==0&&pose==2)headPitch=-.22f; /* relieved head lift */
 else if(role==0&&worried)headPitch=.20f;
 else if(role==0&&happy)headPitch=-.12f;
 actor_head_joint(g,x+sway,y,.515f+bob,headPitch,
     variant==0?238:variant==1?190:variant==2?216:247,
     variant==0?188:variant==1?139:variant==2?161:205,
     variant==0?148:variant==1?103:variant==2?119:169);
 int hairR=variant==0?48:variant==1?75:variant==2?95:62;
 int hairG=variant==0?38:variant==1?52:variant==2?65:47;
 int hairB=variant==2?78:43;
 box(g,x-.10f+sway,y-.06f,x+.10f+sway,y+.06f,.47f+bob,.57f+bob,variant==0?238:variant==1?190:variant==2?216:247,variant==0?188:variant==1?139:variant==2?161:205,variant==0?148:variant==1?103:variant==2?119:169);
 box(g,x-.085f+sway,y-.075f,x+.085f+sway,y+.045f,.59f+bob,.64f+bob,hairR,hairG,hairB);
 box(g,x-.065f+sway,y-.06f,x+.065f+sway,y+.025f,.64f+bob,.665f+bob,hairR,hairG,hairB);
 if(role!=0)box(g,x-.055f+sway,y+.055f,x+.055f+sway,y+.068f,.39f+bob,.43f+bob,245,225,170);
 if(role==1)box(g,x-.018f+sway,y+.055f,x+.018f+sway,y+.07f,.24f,.42f,65,145,170);
 if(role==2)box(g,x-.06f+sway,y-.05f,x+.06f+sway,y+.03f,.64f,.69f,245,250,245);
 /* Distinct original illness silhouettes: fish head, voxel body, warning crest,
    spring-bounce and a warm oversized bulb. */
 if(role==0&&!curedLook&&disease==DISEASE_COMPLEX){
  box(g,x-.12f+sway,y-.085f,x+.12f+sway,y+.085f,.20f+bob,.43f+bob,158,98,218);
  box(g,x-.07f+sway,y+.085f,x-.02f+sway,y+.10f,.29f+bob,.34f+bob,245,210,100);
  box(g,x+.02f+sway,y+.085f,x+.07f+sway,y+.10f,.35f+bob,.40f+bob,105,225,230);
  box(g,x-.085f+sway,y-.04f,x-.035f+sway,y+.01f,.48f+bob,.53f+bob,80,220,235);
  box(g,x+.035f+sway,y-.01f,x+.085f+sway,y+.04f,.49f+bob,.54f+bob,255,205,90);
 }
 if(role==0&&!curedLook&&disease==DISEASE_MODERATE){
  box(g,x-.105f+sway,y-.085f,x+.105f+sway,y+.085f,.45f+bob,.60f+bob,80,185,210);
  box(g,x-.055f+sway,y+.085f,x+.055f+sway,y+.15f,.46f+bob,.51f+bob,245,155,105);
  box(g,x-.15f+sway,y-.035f,x-.105f+sway,y+.04f,.48f+bob,.56f+bob,75,150,205);
  box(g,x+.105f+sway,y-.035f,x+.15f+sway,y+.04f,.48f+bob,.56f+bob,75,150,205);
  box(g,x-.07f+sway,y+.085f,x-.02f+sway,y+.10f,.54f+bob,.59f+bob,250,245,220);
  box(g,x+.02f+sway,y+.085f,x+.07f+sway,y+.10f,.54f+bob,.59f+bob,250,245,220);
  box(g,x-.055f+sway,y+.10f,x-.035f+sway,y+.11f,.55f+bob,.58f+bob,40,60,80);
  box(g,x+.035f+sway,y+.10f,x+.055f+sway,y+.11f,.55f+bob,.58f+bob,40,60,80);
 }
 if(role==0&&!curedLook&&disease==DISEASE_WARD_ONLY){
  float lift=((game.tick/4)&1)?.025f:0.0f;
  box(g,x-.045f+sway,y-.045f,x+.045f+sway,y+.045f,.64f+bob,.69f+bob,115,145,155);
  box(g,x-.095f+sway,y-.08f,x+.095f+sway,y+.08f,.69f+bob+lift,.79f+bob+lift,255,195,70);
  box(g,x-.065f+sway,y-.055f,x+.065f+sway,y+.055f,.79f+bob+lift,.84f+bob+lift,255,232,140);
 }
 if(role==0&&!curedLook&&disease==DISEASE_BOUNCY){
  /* A tiny spring crest and oversized bouncing shoes. */
  box(g,x-.105f+sway,y+.015f,x-.01f+sway,y+.105f,.02f,.075f,255,170,65);
  box(g,x+.01f+sway,y+.015f,x+.105f+sway,y+.105f,.02f,.075f,255,170,65);
  box(g,x-.04f+sway,y-.025f,x+.04f+sway,y+.025f,.64f+bob,.67f+bob,230,125,55);
  float lift=((game.tick/3)&1)?.045f:0.0f;
  box(g,x-.035f+sway,y-.025f,x+.035f+sway,y+.025f,.65f+bob+lift,.69f+bob+lift,255,225,105);
  box(g,x-.018f+sway,y-.01f,x+.018f+sway,y+.01f,.69f+bob+lift,.75f+bob+lift,245,165,55);
 }
 if(role==0&&!curedLook&&disease==DISEASE_CRITICAL){
  int blink=(game.tick/5)&1;
  box(g,x-.045f+sway,y-.035f,x+.045f+sway,y+.035f,.66f+bob,.72f+bob,blink?255:180,45,55);
  box(g,x-.025f+sway,y-.015f,x+.025f+sway,y+.015f,.72f+bob,.77f+bob,255,235,180);
 }
 /* Facial expressions are readable even at the PS2's low output resolution. */
 if(role==0&&(curedLook||disease!=DISEASE_MODERATE)){
  int eye=angry?35:happy?55:55;
  box(g,x-.053f+sway,y+.075f,x-.032f+sway,y+.087f,.515f+bob,.538f+bob,eye,45,55);
  box(g,x+.032f+sway,y+.075f,x+.053f+sway,y+.087f,.515f+bob,.538f+bob,eye,45,55);
  if(happy){
   box(g,x-.035f+sway,y+.078f,x-.018f+sway,y+.09f,.49f+bob,.50f+bob,120,55,65);
   box(g,x-.018f+sway,y+.078f,x+.018f+sway,y+.09f,.475f+bob,.49f+bob,120,55,65);
   box(g,x+.018f+sway,y+.078f,x+.035f+sway,y+.09f,.49f+bob,.50f+bob,120,55,65);
  }else if(worried){
   box(g,x-.055f+sway,y+.075f,x-.018f+sway,y+.09f,.548f+bob,.56f+bob,85,55,55);
   box(g,x+.018f+sway,y+.075f,x+.055f+sway,y+.09f,.548f+bob,.56f+bob,85,55,55);
   box(g,x-.02f+sway,y+.078f,x+.02f+sway,y+.09f,.455f+bob,.475f+bob,110,45,55);
  }else if(angry){
   box(g,x-.06f+sway,y+.075f,x-.018f+sway,y+.09f,.55f+bob,.565f+bob,90,45,45);
   box(g,x+.018f+sway,y+.075f,x+.06f+sway,y+.09f,.55f+bob,.565f+bob,90,45,45);
   box(g,x-.025f+sway,y+.078f,x+.025f+sway,y+.09f,.455f+bob,.485f+bob,100,40,50);
  }else{
   box(g,x-.025f+sway,y+.078f,x+.025f+sway,y+.09f,.47f+bob,.48f+bob,135,65,75);
  }
 }else if(role!=0){
  box(g,x-.053f+sway,y+.075f,x-.032f+sway,y+.087f,.515f+bob,.538f+bob,55,48,60);
  box(g,x+.032f+sway,y+.075f,x+.053f+sway,y+.087f,.515f+bob,.538f+bob,55,48,60);
  box(g,x-.025f+sway,y+.078f,x+.025f+sway,y+.09f,.47f+bob,.48f+bob,135,65,75);
 }
 if(role==0&&!curedLook&&disease==DISEASE_MODERATE){
  /* The fish-headed patient keeps readable mood changes on the snout. */
  if(happy){
   box(g,x-.025f+sway,y+.15f,x-.008f+sway,y+.16f,.475f+bob,.49f+bob,120,55,65);
   box(g,x-.008f+sway,y+.15f,x+.025f+sway,y+.16f,.465f+bob,.48f+bob,120,55,65);
  }else if(worried||angry){
   box(g,x-.025f+sway,y+.15f,x+.025f+sway,y+.16f,.48f+bob,.50f+bob,100,45,55);
  }else{
   box(g,x-.018f+sway,y+.15f,x+.018f+sway,y+.16f,.47f+bob,.48f+bob,135,65,75);
  }
 }
 if((role!=0||happy)&&(curedLook||disease!=DISEASE_MODERATE)){
  box(g,x-.09f+sway,y+.085f,x-.065f+sway,y+.10f,.485f+bob,.505f+bob,255,145,135);
  box(g,x+.065f+sway,y+.085f,x+.09f+sway,y+.10f,.485f+bob,.505f+bob,255,145,135);
 }
 if(role==0&&!curedLook&&disease==DISEASE_ROUTINE){
  box(g,x-.015f+sway,y-.04f,x+.015f+sway,y+.005f,.65f+bob,.69f+bob,90,235,145);
  box(g,x-.035f+sway,y-.005f,x+.005f+sway,y+.025f,.65f+bob,.69f+bob,90,235,145);
 }
 /* Role accessories add distinct silhouettes with a few flat boxes. */
 if(role==1){ /* doctor coat lapels, stethoscope and ID badge */
  box(g,x-.018f+sway,y+.055f,x-.006f+sway,y+.067f,.30f+bob,.405f+bob,90,165,175);
  box(g,x+.006f+sway,y+.055f,x+.018f+sway,y+.067f,.30f+bob,.405f+bob,90,165,175);
  box(g,x+.035f+sway,y+.061f,x+.065f+sway,y+.075f,.34f+bob,.39f+bob,255,215,105);
  box(g,x-.055f+sway,y-.078f,x+.055f+sway,y-.045f,.665f+bob,.69f+bob,65,145,185);
 }else if(role==2){ /* nurse cap with a tiny coral medical cross */
  box(g,x-.075f+sway,y-.055f,x+.075f+sway,y+.035f,.665f+bob,.70f+bob,250,250,235);
  box(g,x-.012f+sway,y-.012f,x+.012f+sway,y+.012f,.701f+bob,.708f+bob,225,95,105);
  box(g,x-.035f+sway,y+.058f,x+.035f+sway,y+.068f,.31f+bob,.34f+bob,255,235,220);
 }else if(role==3){ /* janitor cap and broom handle */
  box(g,x-.07f+sway,y-.045f,x+.07f+sway,y+.025f,.665f+bob,.70f+bob,245,185,75);
  box(g,x+.085f+sway,y-.02f,x+.105f+sway,y+.015f,.08f,.39f,135,95,65);
  box(g,x+.075f+sway,y-.025f,x+.115f+sway,y+.02f,.08f,.13f,105,175,125);
 }
 /* Stable hair silhouettes distinguish characters at a glance. */
 if(role==0||role==1){
  if(variant==0)box(g,x-.105f+sway,y-.025f,x-.075f+sway,y+.045f,.56f+bob,.625f+bob,hairR,hairG,hairB);
  else if(variant==1)box(g,x+.065f+sway,y-.055f,x+.105f+sway,y+.035f,.55f+bob,.625f+bob,hairR,hairG,hairB);
  else if(variant==2)box(g,x-.045f+sway,y-.085f,x+.045f+sway,y-.045f,.635f+bob,.675f+bob,hairR,hairG,hairB);
  else box(g,x-.085f+sway,y-.035f,x+.085f+sway,y+.015f,.635f+bob,.675f+bob,hairR,hairG,hairB);
 }

}void patient_pos(int slot,float *x,float *y){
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
 if(p->stage==3){
  /* Five beats: machine winding down, reveal, then celebration. */
  if(p->wait<6){
   label(g,s.x-12,s.y-39,"หายแล้ว",1,Z_OVERLAY+4,col(255,225,120));
  }else if(p->wait<18){
   static const char *revealText[DISEASES]={"เยี่ยม!","คิ้วดี!","เข้าที่!","ปลอดภัย!","เด้งดึ๋ง!","เรืองแสง!"};
   int d=p->disease>=0&&p->disease<DISEASES?p->disease:0;
   label(g,s.x-16,s.y-39,revealText[d],1,Z_OVERLAY+4,col(255,245,170));
  }
  gsKit_prim_sprite(g,s.x-13,s.y-25,s.x-5,s.y-17,Z_OVERLAY+2,col(255,220,95));
  gsKit_prim_sprite(g,s.x+8,s.y-28,s.x+17,s.y-19,Z_OVERLAY+2,col(125,235,175));
  label(g,s.x-13,s.y-39,"หายแล้ว",1,Z_OVERLAY+4,col(255,245,170));
 }else if(p->mood){
  u64 moodColor=p->mood==1?col(90,235,130):p->mood==2?col(255,175,55):col(245,65,65);
  gsKit_prim_sprite(g,s.x+8,s.y-23,s.x+19,s.y-12,Z_OVERLAY+2,moodColor);
  label(g,s.x+11,s.y-22,p->mood==1?"H":p->mood==2?"?":"!",1,Z_OVERLAY+3,col(30,35,40));
 }
 if(p->stage==1){
  u64 dxColor=col(90,175,245);
  label(g,s.x-18,s.y-49,"ตรวจ",1,Z_OVERLAY+4,dxColor);
  world_number(g,s.x-3,s.y-49,p->diagnosisConfidence,1,Z_OVERLAY+4,col(245,250,255));
  label(g,s.x+18,s.y-49,"%",1,Z_OVERLAY+4,dxColor);
   int need=game_disease_diagnosis_threshold(p->disease);
   int ready=p->diagnosisSteps>=game_disease_diagnosis_steps(p->disease)&&p->diagnosisConfidence>=need;
   label(g,s.x-16,s.y-28,ready?"พร้อม":"ตรวจ",1,Z_OVERLAY+4,ready?col(95,235,155):col(255,205,95));
   if(p->diagnosisConfidence<need){world_number(g,s.x+12,s.y-28,need,1,Z_OVERLAY+4,col(255,225,155));label(g,s.x+21,s.y-28,"%",1,Z_OVERLAY+4,col(255,225,155));}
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
  const char *status=game_patient_retry_ticks(slot)>0?"ซ้ำ":p->diagnosisForced?"เสี่ยง":game_patient_treating(slot)?"รักษา":"พร้อม";
  u64 statusColor=(game_patient_retry_ticks(slot)>0||p->diagnosisForced)?col(255,175,65):game_patient_treating(slot)?col(115,205,245):col(95,230,155);
  gsKit_prim_sprite(g,s.x-22,s.y-51,s.x+22,s.y-40,Z_OVERLAY+3,col(25,40,55));
  label(g,s.x-17,s.y-49,status,1,Z_OVERLAY+4,statusColor);
  world_number(g,s.x-3,s.y-38,p->diagnosisConfidence,1,Z_OVERLAY+4,col(245,250,255));
  label(g,s.x+17,s.y-38,"%",1,Z_OVERLAY+4,statusColor);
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
  int t=game.tile[y][x];
  if(t==1 && game.nurses>0)actor(g,x+.5f,y+.35f,2,0,-1,0,0,x+y*W);
  if(t==2 && game.doctors>0)actor(g,x+.21f,y+.55f,1,0,-1,0,0,x+y*W);
  if(t==3 && game.nurses>0)actor(g,x+.21f,y+.55f,2,0,-1,0,0,x+y*W);
 }
 for(int n=0;n<2;n++){
  StaffMember *staff=n?game.nurse_staff:game.doctor_staff;
  StaffExtra *extra=n?game.nurse_extra:game.doctor_extra;
  for(int i=0;i<MAX_STAFF;i++)if(staff[i].active&&staff[i].state==STAFF_RESTING&&extra[i].x>=0&&extra[i].x<W&&extra[i].y>=0&&extra[i].y<H)
   actor(g,extra[i].x+.5f,extra[i].y+.5f,n?2:1,0,-1,0,0,i);
 }
 for(int j=0;j<MAX_JANITORS;j++)if(game.janitor[j].active)actor(g,game.janitor[j].x+.5f,game.janitor[j].y+.5f,3,0,-1,0,0,j);
  for(int i=0;i<MAX_PAT;i++)if(game.pat[i].active){
  float x,y;
  patient_pos(i,&x,&y);
  /* Skip all character geometry and feedback when safely off screen. */
  if(!visible(x,y))continue;
  int cured=game.pat[i].stage==3;
  /* First six ticks: last wobble of the illness. Then reveal a healthy
   * face and a short arms-up celebration within the existing cure timer. */
  int reveal=cured&&game.pat[i].wait>=6;
  int stride=cured?0:patient_walk_phase(i);
  int disease=game.pat[i].disease;
  /* Visual-only reactions: never change the simulation or queue positions. */
  if(game.pat[i].stage==2 && game_patient_treating(i)){
   int phase=(game.tick/4+i)%4;
   switch(disease){
    case DISEASE_ROUTINE: x+=(phase==1?.025f:phase==3?-.025f:0); break;
    case DISEASE_MODERATE: y+=(phase==1?.045f:phase==3?-.025f:0); break;
    case DISEASE_COMPLEX: x+=(phase<2?.035f:-.035f); break;
    case DISEASE_CRITICAL: y+=(phase==0?-.045f:phase==2?.045f:0); break;
    case DISEASE_BOUNCY: y+=(phase==1?.075f:phase==3?-.035f:0); break;
    case DISEASE_WARD_ONLY: x+=(phase==1?-.045f:phase==3?.045f:0); break;
   }
  }
  if(reveal){
   /* Each cure has a distinct visual reveal within the existing 24 ticks.
      Offsets affect rendering only, never pathfinding or the saved position. */
   int beat=(game.pat[i].wait-6)/3;
   switch(disease){
    case DISEASE_ROUTINE: y+=beat==0?.035f:0;break; /* polite nod */
    case DISEASE_MODERATE: x+=beat==0?.055f:beat==1?-.025f:0;break; /* brow wiggle */
    case DISEASE_COMPLEX: x+=beat==0?.06f:beat==1?-.04f:0;break; /* pixel snap */
    case DISEASE_CRITICAL: y+=beat==0?-.06f:beat==1?.035f:0;break; /* relieved recoil */
    case DISEASE_BOUNCY: y+=beat==0?.09f:beat==1?.05f:0;break; /* spring bounce */
    case DISEASE_WARD_ONLY: x+=beat==0?-.045f:beat==1?.045f:0;break; /* moonlight sway */
   }
  }
  actor(g,x,y,0,stride,disease,reveal?4:game.pat[i].mood,game.pat[i].stage==2&&game_patient_treating(i)?1:reveal?2:0,i);
  patient_feedback(g,i,x,y);
  if(game.pat[i].queue)box(g,game.pat[i].x+.38f,game.pat[i].y+.38f,game.pat[i].x+.62f,game.pat[i].y+.62f,.02f,.10f,255,190,55);
  if(game.pat[i].vip)box(g,x-.06f,y-.05f,x+.06f,y+.05f,.70f,.78f,255,205,55);
 }
}
static void corridor_decoration(GSGLOBAL *g,int x,int y){
 int style=(x*7+y*11)%3;
 /* Planters hug the back corner; the centre of every corridor tile stays open. */
 box(g,x+.05f,y+.05f,x+.27f,y+.25f,0,.10f,205,125,85);
 box(g,x+.07f,y+.07f,x+.25f,y+.23f,.10f,.15f,125,80,55);
 if(style==0){
  box(g,x+.09f,y+.10f,x+.15f,y+.16f,.15f,.42f,65,165,95);
  box(g,x+.15f,y+.08f,x+.23f,y+.15f,.15f,.37f,90,195,105);
  box(g,x+.10f,y+.16f,x+.21f,y+.22f,.15f,.32f,115,210,115);
 }else if(style==1){
  box(g,x+.10f,y+.10f,x+.16f,y+.16f,.15f,.36f,60,155,95);
  box(g,x+.17f,y+.10f,x+.23f,y+.16f,.15f,.43f,95,195,115);
  box(g,x+.12f,y+.16f,x+.21f,y+.22f,.15f,.39f,70,180,110);
 }else{
  box(g,x+.10f,y+.09f,x+.22f,y+.13f,.15f,.42f,70,165,100);
  box(g,x+.08f,y+.14f,x+.15f,y+.20f,.15f,.36f,100,205,120);
  box(g,x+.17f,y+.14f,x+.24f,y+.20f,.15f,.38f,65,175,105);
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
   room_assets_draw(g,x,y,game.tile[y][x]);
   if(game.tile[y][x]>=1&&game.tile[y][x]<=4){int prestige=game_room_prestige(x,y);
    Point pr=project(x+.82f,y+.12f,1.02f);
    label(g,pr.x-8,pr.y,"P",1,Z_OVERLAY+3,col(245,245,245));world_number(g,pr.x-1,pr.y,prestige,1,Z_OVERLAY+3,
      prestige>=4?col(95,245,150):prestige>=2?col(255,210,90):col(205,205,205));}
   if(game.tile[y][x]<=ROOM_TYPES){Point lv=project(x+.5f,y+.12f,1.02f);world_number(g,lv.x-3,lv.y,game.level[game.tile[y][x]-1]+1,2,Z_OVERLAY+3,col(255,225,95));}
   if(game.broken[y][x]){
    box(g,x+.20f,y+.20f,x+.80f,y+.28f,.72f,.82f,210,45,45);
    box(g,x+.46f,y+.08f,x+.54f,y+.42f,.72f,.82f,210,45,45);
   }
  }else{render_floor_tile(g,x,y,255,232,193);
   if(game.dirt[y][x]>0){int d=game.dirt[y][x];box(g,x+.35f,y+.36f,x+.65f,y+.64f,.008f,.018f,105-d/3,82-d/4,55);}
   else if(game.tile[y][x]==0&&((x*7+y*13)%31==6)&&!game_patient_uses(x,y)&&!(x==game.px&&y==game.py))corridor_decoration(g,x,y);
  }
 }
 /* selected build tile: subtle mode-tinted frame with a gentle pulse */
 int px=game.px,py=game.py,pulse=(game.tick&1)?100:75;
 int cr=game.mode==0?70:game.mode==1?80:game.mode==2?245:145;
 int cg=game.mode==0?225:game.mode==1?165:game.mode==2?190:175;
 int cb=game.mode==0?175:game.mode==1?245:game.mode==2?85:185;
 int preview_cost=0;
 ActionResult placement;
 /* The UI owns the selected size; see ui_build_size(). */
 placement=game_build_preview(ui_build_size(),&preview_cost);
 if(placement==ACT_OK){cr=65;cg=235;cb=135;}else{cr=255;cg=80;cb=65;}
 cr=cr*pulse/100;cg=cg*pulse/100;cb=cb*pulse/100;
 int footprint=ui_build_size()==2&&(game.mode==1||game.mode==2)?2:1;
 for(int yy=py;yy<py+footprint&&yy<H;yy++)for(int xx=px;xx<px+footprint&&xx<W;xx++){
  box(g,xx,yy,xx+1,yy+.045f,0,.09f,cr,cg,cb);
  box(g,xx,yy+.955f,xx+1,yy+1,0,.09f,cr,cg,cb);
  box(g,xx,yy+.045f,xx+.045f,yy+.955f,0,.09f,cr,cg,cb);
  box(g,xx+.955f,yy+.045f,xx+1,yy+.955f,0,.09f,cr,cg,cb);
 }
 box(g,px,py,px+1,py+.055f,0,.09f,cr,cg,cb);box(g,px,py+.945f,px+1,py+1,0,.09f,cr,cg,cb);
 box(g,px,py+.055f,px+.055f,py+.945f,0,.09f,cr,cg,cb);box(g,px+.945f,py+.055f,px+1,py+.945f,0,.09f,cr,cg,cb);
 staff_and_patients(g);
 int gx,gy,life=game_ghost(&gx,&gy);
 if(life>0){
  float bob=(float)((game.tick/2)%8);
  bob=(bob<4?bob:8-bob)*.045f;
  Point q=project(gx+.5f,gy+.5f,.70f+bob);
  if(on_screen(q)){
   /* Rounded friendly jelly ghost with a scalloped base and occasional wink. */
   int drift=((game.tick/5)&1)?1:-1;
   int wink=(game.tick%47)<3;
   u64 mist=GS_SETREG_RGBAQ(165,240,225,0x64,0);
   u64 light=GS_SETREG_RGBAQ(230,255,245,0x72,0);
   gsKit_prim_sprite(g,q.x-6+drift,q.y-7,q.x+6+drift,q.y+5,Z_OVERLAY,mist);
   gsKit_prim_sprite(g,q.x-4+drift,q.y-10,q.x+4+drift,q.y-5,Z_OVERLAY,light);
   gsKit_prim_sprite(g,q.x-9+drift,q.y-3,q.x-5+drift,q.y+3,Z_OVERLAY,mist);
   gsKit_prim_sprite(g,q.x+5+drift,q.y-3,q.x+9+drift,q.y+3,Z_OVERLAY,mist);
   gsKit_prim_sprite(g,q.x-6+drift,q.y+3,q.x-2+drift,q.y+7,Z_OVERLAY,mist);
   gsKit_prim_sprite(g,q.x+2+drift,q.y+3,q.x+6+drift,q.y+7,Z_OVERLAY,mist);
   gsKit_prim_sprite(g,q.x-4+drift,q.y-4,q.x-2+drift,q.y-1,Z_OVERLAY+1,col(70,105,120));
   gsKit_prim_sprite(g,q.x+2+drift,q.y-4,q.x+4+drift,q.y-1,Z_OVERLAY+1,col(70,105,120));
   if(wink)gsKit_prim_sprite(g,q.x-4+drift,q.y-4,q.x-2+drift,q.y-3,Z_OVERLAY+1,col(70,105,120));
   gsKit_prim_sprite(g,q.x-1+drift,q.y+1,q.x+2+drift,q.y+2,Z_OVERLAY+1,col(90,130,140));
   gsKit_prim_sprite(g,q.x-2+drift,q.y+2,q.x-1+drift,q.y+3,Z_OVERLAY+1,col(245,165,165));
  }
 }
}
