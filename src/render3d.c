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
void camera_pan(int sx,int sy){
 float x=(float)sx,y=(float)sy,wx=x,wy=y;
 switch(camturn){case 1:wx=-y;wy=x;break;case 2:wx=-x;wy=-y;break;case 3:wx=y;wy=-x;break;default:break;}
 pan_x+=wx*.045f;pan_y+=wy*.045f;
 if(pan_x>7.0f)pan_x=7.0f;if(pan_x< -7.0f)pan_x=-7.0f;
 if(pan_y>5.0f)pan_y=5.0f;if(pan_y< -5.0f)pan_y=-5.0f;
}

static float ease(float from,float to){return from+(to-from)*0.18f;}
void camera_update(void){
 static const float zooms[ZOOM_LEVELS]={1.0f,1.7f,2.5f};
 float diff=45.0f+90.0f*camturn-angle;
 while(diff>180)diff-=360;
 while(diff<-180)diff+=360;
 angle+=(diff>-1&&diff<1)?diff:diff*0.18f;
 float r=angle*0.0174533f;
 cam_s=sinf(r);cam_c=cosf(r);
 target_x=ease(target_x,(camzoom?game.px+0.5f:W*0.5f)+pan_x);
 target_y=ease(target_y,(camzoom?game.py+0.5f:H*0.5f)+pan_y);
 scale=ease(scale,zooms[camzoom]);
 center_y=ease(center_y,camzoom?226.0f:185.0f);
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
  floor_tile(g,x,y,125,205,190);
  walls(g,x,y,60,160,145);
  box(g,x+.22f,y+.48f,x+.78f,y+.68f,0,.28f,170,112,72);
  box(g,x+.40f,y+.52f,x+.60f,y+.58f,.28f,.48f,55,80,95);
 }else if(t==2){ /* clinic: exam table and cabinet */
  floor_tile(g,x,y,150,190,240);
  walls(g,x,y,75,125,200);
  box(g,x+.34f,y+.26f,x+.66f,y+.76f,0,.22f,95,130,145);
  box(g,x+.32f,y+.24f,x+.68f,y+.78f,.22f,.29f,225,240,235);
  box(g,x+.36f,y+.27f,x+.64f,y+.40f,.29f,.35f,130,205,200);
  box(g,x+.72f,y+.14f,x+.88f,y+.34f,0,.55f,235,235,225);
 }else if(t==3){ /* ward: bed, blanket, pillow, headboard */
  floor_tile(g,x,y,245,205,140);
  walls(g,x,y,210,142,60);
  box(g,x+.28f,y+.20f,x+.72f,y+.80f,0,.20f,110,125,140);
  box(g,x+.30f,y+.40f,x+.70f,y+.79f,.20f,.28f,100,165,225);
  box(g,x+.33f,y+.23f,x+.67f,y+.37f,.20f,.29f,245,245,225);
  box(g,x+.28f,y+.15f,x+.72f,y+.20f,0,.45f,140,95,65);
 }else{ /* corridor floor */
  floor_tile(g,x,y,125,145,155);
  return;
 }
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
static void actor(GSGLOBAL *g,float x,float y,int role,int stride,int disease){
 if(!visible(x,y))return;
 int r=role==1?240:role==2?75:80;
 int gr=role==1?245:role==2?190:195;
 int b=role==1?240:role==2?180:140;
 if(role==0){
  switch(disease){
   case DISEASE_MODERATE:r=85;gr=155;b=235;break;
   case DISEASE_COMPLEX:r=175;gr=115;b=225;break;
   case DISEASE_CRITICAL:r=235;gr=85;b=85;break;
   default:r=80;gr=195;b=140;break;
  }
 }
 float step=role?0:stride?.035f:-.035f;
 box(g,x-.075f,y-.04f+step,x-.012f,y+.04f+step,.02f,.20f,47,61,76);   /* legs */
 box(g,x+.012f,y-.04f-step,x+.075f,y+.04f-step,.02f,.20f,47,61,76);
 box(g,x-.095f,y-.055f,x+.095f,y+.055f,.20f,.43f,r,gr,b);             /* body */
 box(g,x-.14f,y-.035f-step,x-.095f,y+.035f-step,.23f,.42f,r,gr,b);    /* arms */
 box(g,x+.095f,y-.035f+step,x+.14f,y+.035f+step,.23f,.42f,r,gr,b);
 box(g,x-.085f,y-.075f,x+.085f,y+.075f,.43f,.59f,222,168,122);        /* head */
 box(g,x-.092f,y-.083f,x+.092f,y+.045f,.59f,.64f,62,47,43);           /* hair */
 if(role==1)box(g,x-.018f,y+.055f,x+.018f,y+.07f,.24f,.42f,65,145,170); /* tie */
 if(role==2)box(g,x-.06f,y-.05f,x+.06f,y+.03f,.64f,.69f,245,250,245);   /* cap */
}
void patient_pos(int slot,float *x,float *y){
 *x=game.pat[slot].x+.5f+(slot%3-1)*.2f;
 *y=game.pat[slot].y+.82f;
}
static void staff_and_patients(GSGLOBAL *g){
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  int t=game.tile[y][x];
  if(t==1 && game.nurses>0)actor(g,x+.5f,y+.35f,2,0,-1);
  if(t==2 && game.doctors>0)actor(g,x+.21f,y+.55f,1,0,-1);
  if(t==3 && game.nurses>0)actor(g,x+.21f,y+.55f,2,0,-1);
 }
 for(int i=0;i<MAX_PAT;i++)if(game.pat[i].active){
  float x,y;
  patient_pos(i,&x,&y);
  actor(g,x,y,0,(game.tick+i)%2,game.pat[i].disease);
  switch(game.pat[i].disease){
   case DISEASE_MODERATE:box(g,x-.035f,y-.045f,x+.035f,y+.025f,.69f,.76f,85,155,235);break;
   case DISEASE_COMPLEX:box(g,x-.035f,y-.045f,x+.035f,y+.025f,.69f,.76f,175,115,225);break;
   case DISEASE_CRITICAL:box(g,x-.035f,y-.045f,x+.035f,y+.025f,.69f,.76f,235,85,85);break;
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
   if(game.broken[y][x]){
    box(g,x+.20f,y+.20f,x+.80f,y+.28f,.72f,.82f,210,45,45);
    box(g,x+.46f,y+.08f,x+.54f,y+.42f,.72f,.82f,210,45,45);
   }
  }else floor_tile(g,x,y,190,214,204);
 }
 /* cursor: raised yellow frame */
 int px=game.px,py=game.py;
 box(g,px,py,px+1,py+.09f,0,.12f,255,230,70);
 box(g,px,py+.91f,px+1,py+1,0,.12f,255,230,70);
 box(g,px,py+.09f,px+.09f,py+.91f,0,.12f,255,230,70);
 box(g,px+.91f,py+.09f,px+1,py+.91f,0,.12f,255,230,70);
 staff_and_patients(g);
}
