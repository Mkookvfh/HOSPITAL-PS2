#include "game.h"
#include "input.h"
#include "sim.h"
#include "save.h"
#include "audio.h"
#include <libpad.h>
int bulldozePending=0;
/* Error codes: 1 reception, 2 occupied, 3 last reception, 4 invalid tile, 5 cash. */
int build_error(int x,int y,int m){
 if(x<0||x>=W||y<0||y>=H||m<0||m>6)return 4;
 if((m==1||m==2)&&roomcount(1)<1)return 1;
 if(patient_uses(x,y))return 2;
 if(m>=4){if(tile[y][x]!=4||furn[y][x])return 4;}
 else if(tile[y][x])return 4;
 if(money<cost[m])return 5;
 return 0;
}
int demolish_error(int x,int y){
 if(x<0||x>=W||y<0||y>=H||!tile[y][x])return 4;
 if(patient_uses(x,y))return 2;
 if(!furn[y][x] && tile[y][x]==1 && roomcount(1)==1 &&
    (roomcount(2)>0||roomcount(3)>0))return 3;
 return 0;
}
static void build_msg(int e){if(e){msg(15+e);audio_event(AUDIO_ERROR);}}
void input_handle(u32 b){
 u32 hit=b & ~prev;prev=b;

 if(hit & PAD_START){bulldozePending=0;menu=!menu;choice=0;return;}
 if(bulldozePending){
  if(hit & PAD_CIRCLE){bulldozePending=0;return;}
  if(hit & PAD_CROSS){
   int e=demolish_error(px,py);
   if(e)build_msg(e);
   else if(furn[py][px]){int f=furn[py][px];furn[py][px]=0;money+=cost[f+3]/2;audio_event(AUDIO_DEMOLISH);}
   else {int t=tile[py][px];broken[py][px]=0;tile[py][px]=0;money+=cost[t-1]/2;audio_event(AUDIO_DEMOLISH);}
   bulldozePending=0;
  }
  return;
 }
 if(menu==2){
  if(hit & PAD_CIRCLE){menu=1;choice=6;return;}
  if(hit & PAD_UP)choice=(choice+4)%5;
  if(hit & PAD_DOWN)choice=(choice+1)%5;
  if(hit & PAD_CROSS){if(choice==4){menu=1;choice=6;}else if(research_start(choice))msg(12);else msg(13);}
  return;
 }
 if(menu){
  if(hit & PAD_UP)choice=(choice+7)%8;
  if(hit & PAD_DOWN)choice=(choice+1)%8;
  if(hit & PAD_CIRCLE)menu=0;
  if(hit & PAD_CROSS){
   if(choice==0)savegame();
   if(choice==1)loadgame();
   if(choice==2){if(money>=200 && doctors<8){money-=200;docFat[doctors]=0;doctors++;staff=doctors+nurses;msg(4);audio_event(AUDIO_HIRE);}else audio_event(AUDIO_ERROR);}
   if(choice==3){if(money>=150 && nurses<8){money-=150;nurseFat[nurses]=0;nurses++;staff=doctors+nurses;msg(4);audio_event(AUDIO_HIRE);}else audio_event(AUDIO_ERROR);}
   if(choice==4 && doctors>1){doctors--;money+=100;staff=doctors+nurses;msg(4);}
   if(choice==5 && nurses>1){nurses--;money+=75;staff=doctors+nurses;msg(4);}
   if(choice==6){menu=2;choice=0;}else if(choice==7)menu=0;
  }
  return;
 }
 int panMode=(b & PAD_L2) && (b & (PAD_UP|PAD_DOWN|PAD_LEFT|PAD_RIGHT));
 if(panMode){
  /* Pan the view; px/py remain world-grid cursor coordinates. */
  if(b & PAD_UP)cameraPanY-=2.0f;
  if(b & PAD_DOWN)cameraPanY+=2.0f;
  if(b & PAD_LEFT)cameraPanX-=2.0f;
  if(b & PAD_RIGHT)cameraPanX+=2.0f;
  if(cameraPanX>240.0f)cameraPanX=240.0f;
  if(cameraPanX< -240.0f)cameraPanX=-240.0f;
  if(cameraPanY>160.0f)cameraPanY=160.0f;
  if(cameraPanY< -160.0f)cameraPanY=-160.0f;
 }else{
 if(hit & PAD_UP){if(py>0)py--;}
 if(hit & PAD_DOWN){if(py<H-1)py++;}
 if(hit & PAD_LEFT){if(px>0)px--;}
 if(hit & PAD_RIGHT){if(px<W-1)px++;}
 if((hit & PAD_L2) && !(b & (PAD_L1|PAD_R1)) && !(b & (PAD_UP|PAD_DOWN|PAD_LEFT|PAD_RIGHT))){if(zoomLevel>0)zoomLevel--;}
 if((hit & PAD_R2) && !(b & (PAD_L1|PAD_R1))){if(zoomLevel<5)zoomLevel++;}
 if(hit & PAD_L3)viewRot=(viewRot+3)%4;
 if(hit & PAD_R3)viewRot=(viewRot+1)%4;
 if(hit & PAD_L1){if(b & PAD_R2)viewRot=(viewRot+3)%4;else mode=(mode+6)%7;}
 if(hit & PAD_R1){if(b & PAD_R2)viewRot=(viewRot+1)%4;else mode=(mode+1)%7;}
 if(hit & PAD_CROSS){
  if(!heldFurniture && repairroom(px,py))return;
  if(heldFurniture){
   if(tile[py][px]==4 && !furn[py][px] && !patient_uses(px,py)){
    furn[py][px]=heldFurniture;heldFurniture=0;heldX=-1;heldY=-1;msg(9);audio_event(AUDIO_BUILD);
   }else msg(8);
  }else if(mode>=4){
   int e=build_error(px,py,mode);
   if(e)build_msg(e);else {furn[py][px]=mode-3;money-=cost[mode];audio_event(AUDIO_BUILD);}
   }else {int e=build_error(px,py,mode);
   if(e)build_msg(e);
   else {tile[py][px]=mode+1;money-=cost[mode];audio_event(AUDIO_BUILD);}
  }
 }
 if(hit & PAD_SQUARE){
  if(!heldFurniture){
   if(furn[py][px] && tile[py][px]==4 && !patient_uses(px,py)){
    heldFurniture=furn[py][px];heldX=px;heldY=py;furn[py][px]=0;msg(7);
   }else if(patient_uses(px,py))msg(8);
  }
 }
 if(hit & PAD_CIRCLE){
  int t=tile[py][px],busy=patient_uses(px,py);
  if(heldFurniture){
   if(heldX>=0 && heldX<W && heldY>=0 && heldY<H &&
      tile[heldY][heldX]==4 && !furn[heldY][heldX]){
    furn[heldY][heldX]=heldFurniture;heldFurniture=0;heldX=-1;heldY=-1;msg(9);
   }else msg(8);
  }else if(t){
   int e=demolish_error(px,py);
   if(e)build_msg(e);else bulldozePending=1;
  }
 }

 if(hit & PAD_TRIANGLE)paused=!paused;
 if(hit & PAD_SELECT)fast=!fast;
 }

}

