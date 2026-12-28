/* Cutaway room interiors: walls, floors and furniture built from flat boxes.
   Included by render3d.c only, after box()/face() are defined. All designs are
   original; they follow the chunky "dollhouse" look of management games. */

#define BOX_BUDGET 3600
/* Past this, remaining rooms are drawn as floor + one block, so a map packed
   with rooms still fits in the GS queue. */
#define ROOM_BUDGET 5200
/* Small props are skipped when zoomed out (about a pixel wide) or when the
   frame is already crowded, so the GS queue cannot grow without bound. */
static int fine(void){return scale>1.2f&&boxes_drawn<BOX_BUDGET;}

/* Sides only: the cap drawn on top would hide the top face anyway. */
static void sides(GSGLOBAL *g,float x0,float y0,float x1,float y1,float h0,float h1,int r,int gr,int b){
 Point t[4]={project(x0,y0,h1),project(x1,y0,h1),project(x1,y1,h1),project(x0,y1,h1)};
 Point l[4]={project(x0,y0,h0),project(x1,y0,h0),project(x1,y1,h0),project(x0,y1,h0)};
 static const int light[4]={72,84,94,80};
 for(int i=0;i<4;i++){int j=(i+1)%4;face(g,l[i],l[j],t[j],t[i],shade(r,gr,b,light[i]));}
}
/* One wall piece: painted body with a cream cap. */
static void wall_run(GSGLOBAL *g,float x0,float y0,float x1,float y1,float h,int r,int gr,int b){
 sides(g,x0,y0,x1,y1,0,h,r,gr,b);
 box(g,x0-.012f,y0-.012f,x1+.012f,y1+.012f,h,h+.045f,252,244,222);
}
static float wall_height(int side){ /* 1=N 2=E 3=S 4=W; near walls are cut away */
 int far=side==1?cam_c>0:side==3?cam_c<=0:side==4?cam_s>0:cam_s<=0;
 return far?.72f:.12f;
}
/* A box against the inner face of a wall: u along the wall, d out from it. */
static void on_wall(GSGLOBAL *g,int x,int y,int len,int side,float u0,float u1,float d,
                    float h0,float h1,int r,int gr,int b){
 const float in=.12f;
 if(side==1)box(g,x+u0,y+in,x+u1,y+in+d,h0,h1,r,gr,b);
 else if(side==3)box(g,x+u0,y+len-in-d,x+u1,y+len-in,h0,h1,r,gr,b);
 else if(side==4)box(g,x+in,y+u0,x+in+d,y+u1,h0,h1,r,gr,b);
 else box(g,x+len-in-d,y+u0,x+len-in,y+u1,h0,h1,r,gr,b);
}
static void window_on(GSGLOBAL *g,int x,int y,int len,int side,float u){
 on_wall(g,x,y,len,side,u,u+.40f,.014f,.34f,.66f,248,248,240);
 on_wall(g,x,y,len,side,u+.04f,u+.36f,.022f,.38f,.62f,125,205,245);
 if(!fine())return;
 on_wall(g,x,y,len,side,u+.185f,u+.215f,.03f,.38f,.62f,248,248,240);
 on_wall(g,x,y,len,side,u-.01f,u+.41f,.05f,.31f,.34f,210,190,160);
}
static void poster_on(GSGLOBAL *g,int x,int y,int len,int side,float u,int r,int gr,int b){
 on_wall(g,x,y,len,side,u,u+.28f,.014f,.34f,.66f,250,248,232);
 on_wall(g,x,y,len,side,u+.04f,u+.24f,.022f,.52f,.61f,r,gr,b);
 if(!fine())return;
 on_wall(g,x,y,len,side,u+.07f,u+.21f,.022f,.45f,.48f,95,110,125);
 on_wall(g,x,y,len,side,u+.10f,u+.18f,.022f,.39f,.42f,95,110,125);
}
/* Low cabinet with coloured bottles or folders on top. */
static void cabinet_on(GSGLOBAL *g,int x,int y,int len,int side,float u,int r,int gr,int b){
 on_wall(g,x,y,len,side,u,u+.34f,.13f,0,.28f,r,gr,b);
 on_wall(g,x,y,len,side,u-.01f,u+.35f,.145f,.28f,.31f,250,244,225);
 if(!fine())return;
 on_wall(g,x,y,len,side,u+.04f,u+.10f,.07f,.31f,.42f,230,105,100);
 on_wall(g,x,y,len,side,u+.13f,u+.19f,.07f,.31f,.39f,95,175,230);
 on_wall(g,x,y,len,side,u+.22f,u+.30f,.07f,.31f,.36f,120,205,135);
}
static void plant(GSGLOBAL *g,float x,float y){ /* centred, about .22 wide */
 box(g,x-.07f,y-.07f,x+.07f,y+.07f,0,.13f,214,118,78);
 box(g,x-.11f,y-.06f,x+.11f,y+.06f,.17f,.28f,62,160,90);
 box(g,x-.06f,y-.10f,x+.06f,y+.10f,.25f,.35f,86,188,105);
 if(fine())box(g,x-.05f,y-.05f,x+.05f,y+.05f,.35f,.43f,125,212,120);
}
/* Floors sit in thin layers so patterns never fight the base colour. */
static void floor_patch(GSGLOBAL *g,float x0,float y0,float x1,float y1,float h,int r,int gr,int b){
 slab(g,x0,y0,x1,y1,h,col(r,gr,b));
}
static void room_floor(GSGLOBAL *g,int x,int y,int type){
 if(type==1){ /* warm planks */
  floor_patch(g,x,y,x+1,y+1,0,226,176,112);
  floor_patch(g,x,y+.25f,x+1,y+.50f,.006f,238,192,128);
  floor_patch(g,x,y+.75f,x+1,y+1,.006f,238,192,128);
 }else if(type==4){ /* lounge boards with a round-cornered rug */
  floor_patch(g,x,y,x+1,y+1,0,196,146,100);
  floor_patch(g,x+.12f,y+.22f,x+.88f,y+.90f,.006f,238,156,82);
  floor_patch(g,x+.19f,y+.29f,x+.81f,y+.83f,.012f,252,203,118);
 }else{ /* clinic mint and ward blue checker tiles */
  int r=type==2?196:184,gr=type==2?236:218,b=type==2?220:246;
  floor_patch(g,x,y,x+1,y+1,0,r,gr,b);
  floor_patch(g,x,y,x+.5f,y+.5f,.006f,r-30,gr-18,b-14);
  floor_patch(g,x+.5f,y+.5f,x+1,y+1,.006f,r-30,gr-18,b-14);
 }
}
static void wall_colour(int type,int *r,int *gr,int *b){
 if(type==1){*r=246;*gr=158;*b=88;}
 else if(type==2){*r=66;*gr=186;*b=170;}
 else if(type==3){*r=92;*gr=146;*b=226;}
 else{*r=232;*gr=128;*b=120;}
}
/* Single-tile rooms: four walls with a doorway in the near north/south side. */
static void room_shell(GSGLOBAL *g,int x,int y,int type){
 int r,gr,b;wall_colour(type,&r,&gr,&b);
 int entry=cam_c>0?3:1;
 const float a=.04f,z=.96f,t=.07f;
 for(int side=1;side<=4;side++){
  float h=wall_height(side);
  if(type==4&&h<.5f)continue; /* the lounge is walk-through: back walls only */
  float yy=side==1?y+a:y+z-t;
  if(side==1||side==3){
   if(side==entry){
    wall_run(g,x+a,yy,x+.28f,yy+t,h,r,gr,b);
    wall_run(g,x+.72f,yy,x+z,yy+t,h,r,gr,b);
    box(g,x+.26f,yy,x+.31f,yy+t,0,.30f,250,240,215);
    box(g,x+.69f,yy,x+.74f,yy+t,0,.30f,250,240,215);
   }else wall_run(g,x+a,yy,x+z,yy+t,h,r,gr,b);
  }else{
   float xx=side==4?x+a:x+z-t;
   wall_run(g,xx,y+a+t,xx+t,y+z-t,h,r,gr,b);
  }
 }
}
static void room_walls(GSGLOBAL *g,int x,int y){
 int ax,ay,t=game_room_anchor(x,y,&ax,&ay);
 if(!game_layout_big(x,y)){room_shell(g,x,y,t);return;}
 if(x!=ax||y!=ay)return;
 int r,gr,b;wall_colour(t,&r,&gr,&b);
 for(int k=0;k<2;k++){
  /* cell that owns this wall segment, and the wall's box */
  for(int side=1;side<=4;side++){
   int cx=side==4?ax:side==2?ax+1:ax+k,cy=side==1?ay:side==3?ay+1:ay+k;
   float x0=side==4?ax+.04f:side==2?ax+1.89f:ax+k,y0=side==1?ay+.04f:side==3?ay+1.89f:ay+k;
   float x1=side==1||side==3?x0+1:x0+.07f,y1=side==1||side==3?y0+.07f:y0+1;
   float h=wall_height(side);
   if(game.door[cy][cx]!=side){wall_run(g,x0,y0,x1,y1,h,r,gr,b);continue;}
   /* open door: two frame posts */
   if(side==1||side==3){
    box(g,x0+.08f,y0,x0+.17f,y1,0,.46f,250,240,215);
    box(g,x1-.17f,y0,x1-.08f,y1,0,.46f,250,240,215);
   }else{
    box(g,x0,y0+.08f,x1,y0+.17f,0,.46f,250,240,215);
    box(g,x0,y1-.17f,x1,y1-.08f,0,.46f,250,240,215);
   }
  }
 }
 /* windows on one back wall, posters and cabinets on the other */
 int sa=cam_c>0?1:3,sb=cam_s>0?4:2;
 for(int k=0;k<2;k++){
  if(game.door[sa==1?ay:ay+1][ax+k]!=sa)window_on(g,ax,ay,2,sa,k+.30f);
  if(game.door[ay+k][sb==4?ax:ax+1]!=sb){
   if(k)poster_on(g,ax,ay,2,sb,k+.36f,t==2?70:235,t==2?165:100,t==2?225:105);
   else cabinet_on(g,ax,ay,2,sb,k+.32f,t==2?120:135,t==2?190:170,t==2?190:225);
  }
 }
}
/* Box in a tile's local space, turned clockwise in quarter turns. */
static void rbox(GSGLOBAL *g,int x,int y,int rot,float u,float v,float w,float q,
                 float h0,float h1,int r,int gr,int b){
 for(int turn=0;turn<rot;turn++){float nu=1-q,nv=u,nw=1-v,nq=w;u=nu;v=nv;w=nw;q=nq;}
 box(g,x+u,y+v,x+w,y+q,h0,h1,r,gr,b);
}
#define B(u,v,w,q,h0,h1,R,G,Bl) rbox(g,x,y,rot,u,v,w,q,h0,h1,R,G,Bl)
/* Hospital bed, head to local north. */
static void ward_bed(GSGLOBAL *g,int x,int y,int rot){
 B(.31f,.20f,.69f,.82f,.07f,.17f,226,232,238);          /* frame */
 B(.30f,.14f,.70f,.20f,0,.40f,70,120,200);              /* headboard */
 B(.30f,.81f,.70f,.86f,0,.27f,70,120,200);              /* footboard */
 B(.33f,.22f,.67f,.80f,.17f,.22f,250,250,246);          /* mattress */
 B(.32f,.45f,.68f,.81f,.21f,.26f,240,104,112);          /* blanket */
 B(.37f,.24f,.63f,.37f,.22f,.29f,255,255,255);          /* pillow */
 if(!fine())return;
 B(.32f,.43f,.68f,.49f,.25f,.28f,255,238,225);          /* folded sheet */
 B(.29f,.40f,.31f,.70f,.27f,.31f,170,185,200);          /* side rails */
 B(.69f,.40f,.71f,.70f,.27f,.31f,170,185,200);
}
static void drip_stand(GSGLOBAL *g,int x,int y,int rot){
 B(.14f,.17f,.24f,.27f,0,.03f,90,105,125);
 B(.18f,.21f,.20f,.23f,.03f,.62f,180,195,210);
 B(.14f,.19f,.24f,.25f,.50f,.62f,150,225,240);
}
static void heart_monitor(GSGLOBAL *g,int x,int y,int rot){
 B(.12f,.72f,.24f,.84f,0,.30f,200,210,220);
 B(.10f,.71f,.26f,.85f,.30f,.48f,60,78,100);
 int blip=(game.tick/8)&1;
 B(.13f,.74f,.23f,.82f,.48f,.485f,45,95,80);
 if(fine())B(.14f+.04f*blip,.76f,.18f+.04f*blip,.80f,.485f,.50f,110,255,150);
}
static void exam_couch(GSGLOBAL *g,int x,int y,int rot){
 B(.37f,.27f,.63f,.74f,0,.14f,230,234,236);             /* drawer base */
 B(.34f,.22f,.66f,.80f,.14f,.22f,56,142,160);           /* padded top */
 B(.39f,.24f,.61f,.37f,.22f,.28f,130,208,214);          /* head wedge */
 B(.39f,.38f,.61f,.78f,.22f,.228f,250,250,244);         /* paper roll */
 if(fine())B(.40f,.46f,.60f,.54f,.04f,.10f,150,165,180);
}
static void doctor_desk(GSGLOBAL *g,int x,int y,int rot){
 B(.70f,.62f,.90f,.86f,.22f,.27f,196,140,92);           /* top */
 B(.72f,.64f,.76f,.84f,0,.22f,150,100,70);
 B(.84f,.64f,.88f,.84f,0,.22f,150,100,70);
 B(.81f,.66f,.85f,.80f,.30f,.46f,50,62,82);             /* screen */
 if(!fine())return;
 B(.82f,.72f,.84f,.74f,.27f,.30f,90,100,115);
 B(.73f,.68f,.78f,.78f,.27f,.285f,225,230,235);
 B(.73f,.82f,.77f,.85f,.27f,.33f,235,95,85);
}
static void reception_desk(GSGLOBAL *g,int x,int y){
 box(g,x+.20f,y+.54f,x+.80f,y+.68f,0,.24f,232,112,88);
 box(g,x+.14f,y+.42f,x+.22f,y+.66f,0,.24f,232,112,88);
 box(g,x+.78f,y+.42f,x+.86f,y+.66f,0,.24f,232,112,88);
 box(g,x+.18f,y+.51f,x+.82f,y+.71f,.24f,.28f,250,236,205); /* counter */
 box(g,x+.58f,y+.56f,x+.72f,y+.60f,.31f,.45f,50,62,82);    /* monitor */
 if(!fine())return;
 box(g,x+.63f,y+.57f,x+.67f,y+.60f,.28f,.31f,90,100,115);
 box(g,x+.27f,y+.57f,x+.34f,y+.64f,.28f,.32f,255,205,70);  /* bell */
 box(g,x+.40f,y+.58f,x+.50f,y+.66f,.28f,.295f,255,255,250);/* forms */
 box(g,x+.40f,y+.68f,x+.60f,y+.695f,.09f,.17f,255,235,200);
}
static void sofa(GSGLOBAL *g,float x,float y){
 box(g,x+.14f,y+.14f,x+.72f,y+.38f,0,.14f,132,92,190);     /* seat base */
 box(g,x+.14f,y+.12f,x+.72f,y+.19f,.14f,.36f,152,110,212); /* back */
 box(g,x+.10f,y+.12f,x+.17f,y+.40f,0,.23f,116,80,170);     /* arms */
 box(g,x+.69f,y+.12f,x+.76f,y+.40f,0,.23f,116,80,170);
 if(!fine())return;
 box(g,x+.19f,y+.21f,x+.42f,y+.37f,.14f,.18f,180,140,232);
 box(g,x+.45f,y+.21f,x+.67f,y+.37f,.14f,.18f,180,140,232);
 box(g,x+.21f,y+.19f,x+.32f,y+.23f,.18f,.28f,255,205,95);  /* cushion */
}
static void vending_machine(GSGLOBAL *g,float x,float y){
 box(g,x+.78f,y+.12f,x+.93f,y+.38f,0,.66f,224,70,76);
 box(g,x+.765f,y+.15f,x+.78f,y+.32f,.24f,.58f,150,220,245);
 box(g,x+.765f,y+.15f,x+.78f,y+.32f,.08f,.15f,50,55,70);
 if(!fine())return;
 for(int row=0;row<3;row++)box(g,x+.755f,y+.17f,x+.765f,y+.30f,.29f+row*.10f,.33f+row*.10f,
     row==0?255:row==1?120:240,row==0?205:row==1?200:130,row==0?80:row==1?110:80);
}
static void lounge(GSGLOBAL *g,int x,int y){
 sofa(g,x,y);
 vending_machine(g,x,y);
 box(g,x+.34f,y+.62f,x+.66f,y+.78f,.11f,.15f,226,170,112); /* coffee table */
 box(g,x+.47f,y+.67f,x+.53f,y+.73f,0,.11f,140,95,65);
 plant(g,x+.14f,y+.82f);
 if(!fine())return;
 box(g,x+.39f,y+.66f,x+.45f,y+.72f,.15f,.21f,250,250,245);  /* mugs */
 box(g,x+.55f,y+.68f,x+.61f,y+.74f,.15f,.21f,95,185,225);
 box(g,x+.80f,y+.62f,x+.94f,y+.84f,0,.26f,120,135,150);     /* coffee corner */
 box(g,x+.83f,y+.66f,x+.93f,y+.80f,.26f,.44f,60,70,85);
 box(g,x+.82f,y+.70f,x+.83f,y+.76f,.33f,.37f,255,120,90);
}
/* Furniture placed by the player in 2x2 rooms. */
static void interior_object(GSGLOBAL *g,int x,int y,int type,int rot,int roomType){
 if(type==1){
  if(roomType==3){ward_bed(g,x,y,rot);drip_stand(g,x,y,rot);heart_monitor(g,x,y,rot);}
  else{exam_couch(g,x,y,rot);doctor_desk(g,x,y,rot);}
 }else if(type==2){
  plant(g,x+.5f,y+.5f);
 }else if(type==3){
  B(.16f,.32f,.84f,.66f,.13f,.21f,240,178,80);
  B(.16f,.26f,.84f,.34f,.21f,.44f,225,150,66);
  B(.14f,.28f,.20f,.68f,0,.28f,100,112,130);
  B(.80f,.28f,.86f,.68f,0,.28f,100,112,130);
  if(fine())B(.49f,.34f,.51f,.66f,.21f,.23f,200,130,55);
 }else if(type==4){
  B(.36f,.36f,.64f,.64f,0,.05f,100,110,125);
  B(.47f,.47f,.53f,.53f,.05f,.60f,150,160,175);
  B(.34f,.34f,.66f,.66f,.60f,.70f,255,218,115);
  if(fine())B(.40f,.40f,.60f,.60f,.70f,.76f,255,240,180);
 }
}
#undef B
static void render_floor_tile(GSGLOBAL *g,int x,int y,int r,int gr,int b){
 slab(g,x,y,x+1,y+1,0,shade(r,gr,b,(x+y)&1?93:100));
}
static void room_sign(GSGLOBAL *g,float x,float y,int t){
 Point sign=project(x,y,1.10f);const char *name=t==1?"รับ":t==2?"ตรวจ":t==3?"รักษา":"พัก";
 int half=t==1||t==4?16:t==2?22:24; /* fit the word so rooms stay visible */
 gsKit_prim_sprite(g,sign.x-half,sign.y-18,sign.x+half,sign.y-2,Z_OVERLAY+2,
     t==1?col(214,112,52):t==2?col(30,140,130):t==3?col(55,105,190):col(190,80,85));
 label(g,sign.x-half+5,sign.y-13,name,1,Z_OVERLAY+3,col(255,250,225));
}
static void room(GSGLOBAL *g,int x,int y,int t){
 if(t>=1&&boxes_drawn>ROOM_BUDGET){
  int r,gr,b,base=t>=6&&t<=8?t-5:t;
  wall_colour(base,&r,&gr,&b);
  render_floor_tile(g,x,y,r,gr,b);
  box(g,x+.25f,y+.25f,x+.75f,y+.75f,0,.2f,250,244,222);
  return;
 }
 if(game_layout_big(x,y)){
  int ax,ay,base=game_room_anchor(x,y,&ax,&ay);
  room_floor(g,x,y,base);
  room_walls(g,x,y);
  interior_object(g,x,y,game.furniture[y][x],game.rotation[y][x],base);
  if(x==ax&&y==ay)room_sign(g,ax+1.0f,ay+.08f,base);
  if(base==3&&game.furniture[y][x]==1)treatment_machine(g,x,y);
  return;
 }

 if(t>=1&&t<=4){
  room_floor(g,x,y,t);
  room_walls(g,x,y);
  int sa=cam_c>0?1:3,sb=cam_s>0?4:2; /* the two back walls */
  if(t==1){
   reception_desk(g,x,y);
   window_on(g,x,y,1,sa,.30f);
   cabinet_on(g,x,y,1,sb,.33f,120,160,200);
   plant(g,x+.17f,y+.82f);
  }else if(t==2){
   exam_couch(g,x,y,0);
   doctor_desk(g,x,y,0);
   cabinet_on(g,x,y,1,sa,.16f,225,232,235);
   poster_on(g,x,y,1,sa,.60f,70,165,225);
   window_on(g,x,y,1,sb,.30f);
  }else if(t==3){
   ward_bed(g,x,y,0);
   drip_stand(g,x,y,0);
   heart_monitor(g,x,y,0);
   window_on(g,x,y,1,sa,.30f);
   poster_on(g,x,y,1,sb,.36f,235,100,105);
  }else{
   lounge(g,x,y);
   poster_on(g,x,y,1,sb,.46f,245,160,80);
  }
 }else if(t==5){ /* Decorative planter, passable floor tile */
  render_floor_tile(g,x,y,247,225,190);
  plant(g,x+.45f,y+.34f);
  return;
 }else if(t==9||t==10){
  render_floor_tile(g,x,y,247,225,190);
  interior_object(g,x,y,t==9?3:4,0,0);
  return;
 }else if(t>=6&&t<=8){
  int base=t-5;
  int ax,ay;
  if(game_room_anchor(x,y,&ax,&ay)&&x==ax+1&&y==ay+1&&(base==2||base==3)){
   room(g,x,y,base);return; /* second service station */
  }
  room_floor(g,x,y,base);
  /* Additional furnishing on the extension tile. */
  game_room_anchor(x,y,&ax,&ay);
  if(x==ax+1&&y==ay){
   box(g,x+.18f,y+.18f,x+.78f,y+.45f,0,.32f,155,180,185);
   box(g,x+.25f,y+.20f,x+.68f,y+.40f,.32f,.42f,80,150,170);
  }else if(x==ax&&y==ay+1){
   interior_object(g,x,y,3,0,base);
  }
  return;
 }else{ /* corridor floor */
  render_floor_tile(g,x,y,247,225,190);
  if(game.dirt[y][x]>0){int d=game.dirt[y][x];box(g,x+.35f,y+.36f,x+.65f,y+.64f,.008f,.018f,105-d/3,82-d/4,55);}
  return;
 }
 if(t==3)treatment_machine(g,x,y);
 room_sign(g,x+.5f,y+.08f,t);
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
