/* 3D world renderer: perspective camera, flat-shaded boxes, GS Z-buffer.
 * View only: it reads the game state and never changes it. */
#define CAM_DIST 30.0f
#define CAM_FOCAL 750.0f
#define CAM_PITCH_SIN 0.6428f /* 40 degrees */
#define CAM_PITCH_COS 0.7660f
#define CENTER_X 320.0f
#define CENTER_Y 185.0f

static int camturn=0;        /* 0..3, quarter turns */
static float camangle=45.0f; /* eases toward 45+90*camturn */
static float cam_s=0.7071f,cam_c=0.7071f;

typedef struct { float x,y; int z; } Point;

static void camera_update(void){
 float diff=45.0f+90.0f*camturn-camangle;
 while(diff>180)diff-=360;
 while(diff<-180)diff+=360;
 camangle+=(diff>-1&&diff<1)?diff:diff*0.18f;
 float r=camangle*0.0174533f;
 cam_s=sinf(r);cam_c=cosf(r);
}
/* World: x = tile column, y = tile row, h = height. One tile = 1 unit. */
static Point project(float x,float y,float h){
 float wx=x-W*0.5f,wy=y-H*0.5f;
 float u=wx*cam_c-wy*cam_s,v=wx*cam_s+wy*cam_c;
 float d=CAM_DIST-v*CAM_PITCH_COS-h*CAM_PITCH_SIN;
 Point p;
 p.x=CENTER_X+CAM_FOCAL*u/d;
 p.y=CENTER_Y+CAM_FOCAL*(v*CAM_PITCH_SIN-h*CAM_PITCH_COS)/d;
 p.z=(int)(1000000.0f/d); /* larger = nearer */
 return p;
}
static void tri3(GSGLOBAL *g,Point a,Point b,Point c,u64 k){
 gsKit_prim_triangle_3d(g,a.x,a.y,a.z,b.x,b.y,b.z,c.x,c.y,c.z,k);
}
/* Skips faces turned away from the camera (counter-clockwise on screen). */
static void face(GSGLOBAL *g,Point a,Point b,Point c,Point d,u64 k){
 if((c.x-a.x)*(d.y-b.y)-(c.y-a.y)*(d.x-b.x)<=0)return;
 tri3(g,a,b,c,k);tri3(g,a,c,d,k);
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
 for(int i=0;i<4;i++){int j=(i+1)%4;face(g,l[i],l[j],t[j],t[i],shade(r,gr,b,light[i]));}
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
static void room3d(GSGLOBAL *g,int x,int y,int t){
 if(t==1){ /* reception: desk and monitor */
  slab(g,x+.04f,y+.04f,x+.96f,y+.96f,.02f,col(125,205,190));
  walls(g,x,y,60,160,145);
  box(g,x+.22f,y+.48f,x+.78f,y+.68f,.02f,.28f,170,112,72);
  box(g,x+.40f,y+.52f,x+.60f,y+.58f,.28f,.48f,55,80,95);
 }else if(t==2){ /* clinic: exam table and cabinet */
  slab(g,x+.04f,y+.04f,x+.96f,y+.96f,.02f,col(150,190,240));
  walls(g,x,y,75,125,200);
  box(g,x+.34f,y+.26f,x+.66f,y+.76f,.02f,.22f,95,130,145);
  box(g,x+.32f,y+.24f,x+.68f,y+.78f,.22f,.29f,225,240,235);
  box(g,x+.36f,y+.27f,x+.64f,y+.40f,.29f,.35f,130,205,200);
  box(g,x+.72f,y+.14f,x+.88f,y+.34f,.02f,.55f,235,235,225);
 }else if(t==3){ /* ward: bed, blanket, pillow, headboard */
  slab(g,x+.04f,y+.04f,x+.96f,y+.96f,.02f,col(245,205,140));
  walls(g,x,y,210,142,60);
  box(g,x+.28f,y+.20f,x+.72f,y+.80f,.02f,.20f,110,125,140);
  box(g,x+.30f,y+.40f,x+.70f,y+.79f,.20f,.28f,100,165,225);
  box(g,x+.33f,y+.23f,x+.67f,y+.37f,.20f,.29f,245,245,225);
  box(g,x+.28f,y+.15f,x+.72f,y+.20f,.02f,.45f,140,95,65);
 }else{ /* corridor floor */
  slab(g,x+.03f,y+.03f,x+.97f,y+.97f,.02f,col(125,145,155));
 }
}
/* People, centred on (x,y). role: 0 patient, 1 doctor, 2 nurse.
 * stride swaps which foot is forward; they face +y. */
static void actor3d(GSGLOBAL *g,float x,float y,int role,int stride){
 int r=role==1?240:role==2?75:220,gr=role==1?245:role==2?190:145,b=role==1?240:role==2?180:75;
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
/* Ground slab, floor tiles, rooms and cursor. */
static void world3d(GSGLOBAL *g){
 box(g,-.35f,-.35f,W+.35f,H+.35f,-.6f,-.04f,95,145,105);
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  if(tile[y][x])room3d(g,x,y,tile[y][x]);
  else slab(g,x+.02f,y+.02f,x+.98f,y+.98f,0,(x+y)&1?col(172,198,188):col(190,214,204));
 }
 /* cursor: raised yellow frame */
 box(g,px,py,px+1,py+.09f,.02f,.12f,255,230,70);
 box(g,px,py+.91f,px+1,py+1,.02f,.12f,255,230,70);
 box(g,px,py+.09f,px+.09f,py+.91f,.02f,.12f,255,230,70);
 box(g,px+.91f,py+.09f,px+1,py+.91f,.02f,.12f,255,230,70);
}
