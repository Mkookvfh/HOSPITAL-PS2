#include "game.h"
#include "input.h"
#include "sim.h"
#include "save.h"
#include "audio.h"
#include <libpad.h>
void input_handle(u32 b){
 u32 hit=b & ~prev;prev=b;
 if(hit)audio_beep();
 if(hit & PAD_START){menu=!menu;choice=0;return;}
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
   if(choice==2 && money>=200 && doctors<8){money-=200;docFat[doctors]=0;doctors++;staff=doctors+nurses;msg(4);}
   if(choice==3 && money>=150 && nurses<8){money-=150;nurseFat[nurses]=0;nurses++;staff=doctors+nurses;msg(4);}
   if(choice==4 && doctors>1){doctors--;money+=100;staff=doctors+nurses;msg(4);}
   if(choice==5 && nurses>1){nurses--;money+=75;staff=doctors+nurses;msg(4);}
   if(choice==6){menu=2;choice=0;}else if(choice==7)menu=0;
  }
  return;
 }
 if(hit & PAD_UP){if(py>0)py--;}
 if(hit & PAD_DOWN){if(py<H-1)py++;}
 if(hit & PAD_LEFT){if(px>0)px--;}
 if(hit & PAD_RIGHT){if(px<W-1)px++;}
 if((hit & PAD_L2) && !(b & (PAD_L1|PAD_R1))){if(zoomLevel>0)zoomLevel--;}
 if((hit & PAD_R2) && !(b & (PAD_L1|PAD_R1))){if(zoomLevel<5)zoomLevel++;}
 if(hit & PAD_L3)viewRot=(viewRot+3)%4;
 if(hit & PAD_R3)viewRot=(viewRot+1)%4;
 if(hit & PAD_L1){if(b & PAD_R2)viewRot=(viewRot+3)%4;else mode=(mode+6)%7;}
 if(hit & PAD_R1){if(b & PAD_R2)viewRot=(viewRot+1)%4;else mode=(mode+1)%7;}
 if(hit & PAD_CROSS){
  if(!heldFurniture && repairroom(px,py))return;
  if(heldFurniture){
   if(tile[py][px]==4 && !furn[py][px] && !patient_uses(px,py)){
    furn[py][px]=heldFurniture;heldFurniture=0;heldX=-1;heldY=-1;msg(9);
   }else msg(8);
  }else if(mode>=4){
   if(tile[py][px]==4 && !furn[py][px] && money>=cost[mode] && !patient_uses(px,py)){
    furn[py][px]=mode-3;money-=cost[mode];
   }
  }else if(mode==2 && roomcount(2)<1){msg(5);}
  else if(!tile[py][px] && money>=cost[mode]){tile[py][px]=mode+1;money-=cost[mode];}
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
  }else if(!busy && furn[py][px]){int f=furn[py][px];furn[py][px]=0;money+=cost[f+3]/2;}
  else if(t && !furn[py][px]){
   int affected=0;
   if(t!=4)for(int j=0;j<MAX_PAT;j++){
    Patient *p=&pat[j];
    if(p->active && p->x==px && p->y==py && p->stage<3){
     affected=1;p->wait=0;p->patience-=20;
     if(p->patience<=0){p->active=0;angry++;}
    }
   }
   if(affected){reputation-=15;if(reputation<0)reputation=0;msg(10);}
   broken[py][px]=0;tile[py][px]=0;money+=cost[t-1]/2;
  }
 }

 if(hit & PAD_TRIANGLE)paused=!paused;
 if(hit & PAD_SELECT)fast=!fast;
}

