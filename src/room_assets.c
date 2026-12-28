/* Hospital Isometric Rooms: compact, reusable PS2-friendly props.
 * Deterministic flat-shaded geometry; no texture uploads, heap allocations,
 * or per-frame asset loading. Every object is composed from GS-friendly boxes.
 */
#include "room_assets.h"
#include "render3d.h"
#include "game.h"
#include "map.h"

static void prop(GSGLOBAL *g,float x0,float y0,float x1,float y1,float z0,float z1,int r,int green,int b){
 render3d_box(g,x0,y0,x1,y1,z0,z1,r,green,b);
}
static void reception_props(GSGLOBAL *g,int x,int y){
 /* Reception terminal, keyboard and visitor chair. */
 prop(g,x+.56f,y+.45f,x+.70f,y+.51f,.48f,.62f,48,67,82);
 prop(g,x+.575f,y+.452f,x+.685f,y+.505f,.62f,.635f,105,205,220);
 prop(g,x+.48f,y+.40f,x+.58f,y+.45f,.30f,.33f,65,80,92);
 prop(g,x+.12f,y+.76f,x+.29f,y+.88f,0,.12f,65,105,145);
 prop(g,x+.14f,y+.77f,x+.27f,y+.85f,.12f,.27f,90,145,180);
}
static void clinic_props(GSGLOBAL *g,int x,int y){
 /* Diagnostic monitor on the cabinet and a compact instrument trolley. */
 prop(g,x+.72f,y+.12f,x+.88f,y+.27f,.34f,.55f,75,95,112);
 prop(g,x+.735f,y+.13f,x+.865f,y+.245f,.55f,.565f,90,210,220);
 prop(g,x+.12f,y+.13f,x+.27f,y+.29f,0,.25f,180,195,195);
 prop(g,x+.13f,y+.14f,x+.26f,y+.27f,.25f,.29f,235,245,235);
 prop(g,x+.17f,y+.17f,x+.22f,y+.23f,.29f,.34f,80,165,190);
}
static void ward_props(GSGLOBAL *g,int x,int y){
 /* IV pole, fluid bag and bedside monitor. */
 prop(g,x+.79f,y+.16f,x+.83f,y+.20f,0,.67f,115,130,140);
 prop(g,x+.74f,y+.13f,x+.88f,y+.22f,.58f,.70f,205,230,235);
 prop(g,x+.755f,y+.145f,x+.865f,y+.205f,.70f,.715f,100,205,215);
 prop(g,x+.12f,y+.12f,x+.27f,y+.29f,0,.24f,135,105,80);
 prop(g,x+.13f,y+.13f,x+.26f,y+.28f,.24f,.28f,195,215,215);
}
static void lounge_props(GSGLOBAL *g,int x,int y){
 /* Lockers at the rear and a water dispenser near the lounge wall. */
 prop(g,x+.08f,y+.04f,x+.25f,y+.10f,0,.52f,85,125,155);
 prop(g,x+.27f,y+.04f,x+.44f,y+.10f,0,.52f,95,140,165);
 prop(g,x+.10f,y+.045f,x+.23f,y+.075f,.38f,.42f,225,205,125);
 prop(g,x+.29f,y+.045f,x+.42f,y+.075f,.38f,.42f,225,205,125);
 prop(g,x+.72f,y+.76f,x+.88f,y+.91f,0,.48f,205,225,225);
 prop(g,x+.75f,y+.79f,x+.85f,y+.87f,.48f,.52f,95,190,210);
}
static void decor_props(GSGLOBAL *g,int x,int y,int type){
 if(type==5){ /* layered plant leaves */
  prop(g,x+.30f,y+.22f,x+.40f,y+.34f,.43f,.59f,75,175,105);
  prop(g,x+.43f,y+.18f,x+.57f,y+.31f,.43f,.66f,95,195,115);
  prop(g,x+.55f,y+.25f,x+.68f,y+.38f,.43f,.60f,65,155,95);
 }else if(type==9){ /* bench feet and arm rests */
  prop(g,x+.20f,y+.30f,x+.28f,y+.38f,0,.22f,105,85,70);
  prop(g,x+.72f,y+.30f,x+.80f,y+.38f,0,.22f,105,85,70);
  prop(g,x+.14f,y+.24f,x+.25f,y+.69f,.27f,.43f,150,105,75);
  prop(g,x+.75f,y+.24f,x+.86f,y+.69f,.27f,.43f,150,105,75);
 }else if(type==10){ /* lamp shade and warm cap */
  prop(g,x+.29f,y+.29f,x+.71f,y+.71f,.64f,.70f,245,205,105);
  prop(g,x+.36f,y+.36f,x+.64f,y+.64f,.70f,.73f,255,235,165);
 }
}
static void large_room_props(GSGLOBAL *g,int x,int y,int room_type,int ax,int ay){
 int ox=x-ax,oy=y-ay;
 int furniture=game.furniture[y][x],door=game.door[y][x];
 if(x==ax&&y==ay){
  /* Back-wall room identity panel. */
  prop(g,x+.12f,y+.08f,x+.40f,y+.13f,.58f,.78f,room_type==2?55:65,145,170);
  prop(g,x+.17f,y+.09f,x+.35f,y+.12f,.64f,.72f,room_type==2?135:155,225,225);
 }
 if(furniture==1){
  /* Match the station to its room type without changing its gameplay data. */
  if(room_type==2){
   prop(g,x+.70f,y+.15f,x+.88f,y+.27f,.38f,.58f,55,80,100);
   prop(g,x+.715f,y+.16f,x+.865f,y+.25f,.58f,.595f,95,215,225);
  }else{
   prop(g,x+.77f,y+.13f,x+.84f,y+.19f,.70f,.78f,115,135,145);
   prop(g,x+.73f,y+.12f,x+.88f,y+.20f,.78f,.82f,205,230,235);
  }
  return;
 }
 /* Do not cover user-placed props or the doorway. */
 if(furniture!=0||door)return;
 if(room_type==2){
  if(ox==1&&oy==0){ /* diagnostic cabinet */
   prop(g,x+.18f,y+.18f,x+.78f,y+.43f,0,.36f,175,195,195);
   prop(g,x+.24f,y+.20f,x+.70f,y+.39f,.36f,.41f,90,165,185);
  }else if(ox==0&&oy==1){ /* hand-wash sink */
   prop(g,x+.24f,y+.24f,x+.76f,y+.54f,0,.30f,205,220,215);
   prop(g,x+.33f,y+.29f,x+.67f,y+.48f,.30f,.34f,95,175,190);
   prop(g,x+.47f,y+.18f,x+.53f,y+.27f,.34f,.48f,135,150,155);
  }else if(ox==1&&oy==1){ /* doctor stool */
   prop(g,x+.36f,y+.35f,x+.64f,y+.61f,0,.12f,75,125,145);
   prop(g,x+.43f,y+.42f,x+.57f,y+.56f,.12f,.34f,100,155,170);
  }
 }else{
  if(ox==1&&oy==0){ /* bedside cabinet */
   prop(g,x+.20f,y+.20f,x+.72f,y+.48f,0,.30f,145,115,90);
   prop(g,x+.23f,y+.23f,x+.69f,y+.44f,.30f,.34f,195,220,220);
  }else if(ox==0&&oy==1){ /* privacy screen */
   prop(g,x+.76f,y+.14f,x+.83f,y+.84f,0,.82f,105,155,170);
   prop(g,x+.70f,y+.18f,x+.89f,y+.78f,.82f,.87f,145,205,205);
  }else if(ox==1&&oy==1){ /* spare IV stand */
   prop(g,x+.46f,y+.47f,x+.51f,y+.52f,0,.72f,115,130,140);
   prop(g,x+.35f,y+.39f,x+.63f,y+.57f,.60f,.73f,205,230,235);
  }
 }
}
void room_assets_draw(GSGLOBAL *g,int x,int y,int tile_type){
 int ax=x,ay=y,room_type=tile_type;
 if(tile_type>=6&&tile_type<=8)room_type=game_room_anchor(x,y,&ax,&ay);
 else if(tile_type>=1&&tile_type<=3){
  int found=game_room_anchor(x,y,&ax,&ay);
  if(found>=1&&found<=3)room_type=found;
 }
 if(room_type>=1&&room_type<=3&&game_layout_big(x,y)){
  large_room_props(g,x,y,room_type,ax,ay);
  return;
 }
 switch(tile_type){
  case 1: reception_props(g,x,y);break;
  case 2: clinic_props(g,x,y);break;
  case 3: ward_props(g,x,y);break;
  case 4: lounge_props(g,x,y);break;
  case 5: case 9: case 10: decor_props(g,x,y,tile_type);break;
  default:break;
 }
}
