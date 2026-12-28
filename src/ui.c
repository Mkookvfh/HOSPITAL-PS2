#include <libpad.h>
#include "gfx.h"
#include "ui.h"
#include "focus.h"
#include "game.h"
#include "map.h"
#include "save.h"
#include "audio.h"
#include "fx.h"
#include "render3d.h"
#include "balance.h"
#include "balance_telemetry.h"

enum { ITEM_SAVE, ITEM_LOAD, ITEM_DOCTOR, ITEM_NURSE, ITEM_FIRE_DOCTOR, ITEM_FIRE_NURSE,
       ITEM_UP_RECEPTION, ITEM_UP_CLINIC, ITEM_UP_WARD, ITEM_TRAIN_DOCTOR, ITEM_TRAIN_NURSE, ITEM_FORCE_TREAT, ITEM_JANITOR, ITEM_RESEARCH, ITEM_MUSIC, ITEM_HELP, ITEM_GOALS, ITEM_RESUME, ITEMS };
typedef enum { NOTE_SAVED, NOTE_LOADED, NOTE_CARD, NOTE_HIRED, NOTE_CLINIC, NOTE_PATIENT,
               NOTE_MONEY, NOTE_RESEARCH, NOTE_MAX, NOTE_UPGRADED, NOTE_CONFIRM, NOTE_REPAIRED, NOTE_REPAIR_CASH, NOTE_CANCELLED, NOTE_BLOCKED, NOTE_FIRED, NOTE_RESEARCH_STARTED, NOTE_RESEARCH_DONE, NOTE_FORCED, NOTE_NO_DIAGNOSIS, NOTE_NEED_STAR } Note;
static const char *notes[]={"บันทึกแล้ว","โหลดแล้ว","การ์ดผิดพลาด","จ้างแล้ว","ต้องสร้างห้องตรวจ",
 "มีผู้ป่วยขวางอยู่","เงินไม่เพียงพอ","แต้มวิจัยไม่พอ","ระดับสูงสุดแล้ว","อัปเกรดห้องแล้ว",
 "กากบาท: ยืนยัน  วงกลม: ยกเลิก","ซ่อมอุปกรณ์แล้ว","ค่าซ่อม 100","ยกเลิกการรื้อถอน","พื้นที่นี้ใช้ไม่ได้","เลิกจ้างแล้ว ได้เงินคืนครึ่งหนึ่ง","เริ่มวิจัยแล้ว","วิจัยสำเร็จ","ส่งรักษาแบบเร่งด่วน","ไม่มีผู้ป่วยรอตรวจ","ต้องได้ดาวก่อนจึงขยายหรือจ้างเพิ่ม"};

static int buildSize=1,layoutMode=0,layoutTool=1,layoutRot=0;
static int menu=0,choice=0,note=0,note_time=0,bulldozePending=0,helpPage=0;
static int tip=-1,tipFrames=0;
static u32 prev=0;
static int researchChoice=0,lastTech=-1,trainingSpecialty[2]={0,0};
/* Specialty colors: general gray, diagnosis/ward green, research/support blue. */
static u64 specialty_color(int spec){return spec==1?col(100,220,170):spec==2?col(110,185,255):col(205,210,220);}
static u64 fatigue_color(int v){return v>=75?col(255,85,75):v>=45?col(255,195,75):col(100,220,170);}
static u64 happiness_color(int v){return v<35?col(255,85,75):v<65?col(255,195,75):col(100,220,170);}

int ui_menu_open(void){return menu;}
static void notify(Note n){note=n;note_time=150;}
/* Sound and message for the outcome of a game action. */
static void report(ActionResult r,Sfx ok){
 (void)ok;
 if(r==ACT_OK)return;
 if(r==ACT_NEED_STAR){audio_play(SFX_ERROR);notify(NOTE_NEED_STAR);return;}
 if(r==ACT_BLOCKED){audio_play(SFX_ERROR);notify(NOTE_BLOCKED);return;}
 audio_play(SFX_ERROR);
 notify(r==ACT_NO_MONEY?NOTE_MONEY:r==ACT_NO_RESEARCH?NOTE_RESEARCH:r==ACT_MAX?NOTE_MAX:
        r==ACT_NO_PATIENT?NOTE_NO_DIAGNOSIS:r==ACT_PATIENT_HERE?NOTE_PATIENT:NOTE_CLINIC);
}
static void select_item(void){
 ActionResult r;
 int on;
 switch(choice){
 case ITEM_SAVE:
  if(save_game(audio_music()))notify(NOTE_SAVED);else{notify(NOTE_CARD);audio_play(SFX_ERROR);}
  break;
 case ITEM_LOAD:
  if(load_game(&on)){balance_telemetry_reset();audio_set_music(on);fx_reset();tip=-1;tipFrames=0;lastTech=game.tech;bulldozePending=0;notify(NOTE_LOADED);}
  else{notify(NOTE_CARD);audio_play(SFX_ERROR);}
  break;
 case ITEM_DOCTOR: case ITEM_NURSE:
  r=game_hire(choice==ITEM_NURSE);report(r,SFX_BUILD);if(r==ACT_OK)notify(NOTE_HIRED);break;
 case ITEM_FIRE_DOCTOR: case ITEM_FIRE_NURSE:
  r=game_fire(choice==ITEM_FIRE_NURSE);report(r,SFX_SELL);if(r==ACT_OK)notify(NOTE_FIRED);break;
 case ITEM_UP_RECEPTION: case ITEM_UP_CLINIC: case ITEM_UP_WARD:
  r=game_upgrade(choice-ITEM_UP_RECEPTION);report(r,SFX_UPGRADE);
  if(r==ACT_OK)notify(NOTE_UPGRADED);
  break;
 case ITEM_JANITOR:r=game_janitor_hire();report(r,SFX_HIRE);if(r==ACT_OK)notify(NOTE_HIRED);break;
  case ITEM_TRAIN_DOCTOR: case ITEM_TRAIN_NURSE:
  r=game_staff_train(choice==ITEM_TRAIN_NURSE,trainingSpecialty[choice==ITEM_TRAIN_NURSE]);report(r,SFX_UPGRADE);if(r==ACT_OK)notify(NOTE_HIRED);break;
 case ITEM_FORCE_TREAT:
  r=game_force_treatment();report(r,SFX_UPGRADE);if(r==ACT_OK){notify(NOTE_FORCED);audio_play(SFX_UPGRADE);}break;
 case ITEM_RESEARCH:r=game_start_project(researchChoice);report(r,SFX_UPGRADE);if(r==ACT_OK)notify(NOTE_RESEARCH_STARTED);break;
 case ITEM_HELP: helpPage=1;break;
 case ITEM_GOALS: helpPage=2;break;
 case ITEM_MUSIC: audio_set_music(!audio_music());break;
 default: menu=0;
 }
}
/* D-pad follows the screen: rotate the step with the camera. */
static int cursor_repeat=0;
static void move_cursor(u32 hit){
 static const int dir[4][2]={{0,-1},{1,0},{0,1},{-1,0}}; /* up,right,down,left */
 const u32 key[4]={PAD_UP,PAD_RIGHT,PAD_DOWN,PAD_LEFT};
 for(int i=0;i<4;i++)if(hit & key[i]){
  int d=(i+4-camera_cursor_turn())%4,nx=game.px+dir[d][0],ny=game.py+dir[d][1];
  if(nx>=0&&nx<W&&ny>=0&&ny<H){game.px=nx;game.py=ny;camera_cursor_moved();audio_play(SFX_MOVE);}
 }
}
void ui_input(u32 buttons){
 u32 hit=buttons & ~prev;prev=buttons;
 camera_pan(0,0); /* release pan even when a menu or dialog opens */
 camera_rotate(0); /* orbit input is per-frame; menus always release it */
 if(hit & PAD_START){menu=!menu;choice=0;bulldozePending=0;helpPage=0;audio_play(SFX_MOVE);return;}
 if(menu){
  if(helpPage){if(helpPage==2&&(hit&PAD_RIGHT))helpPage=3;else if(helpPage==3&&(hit&PAD_LEFT))helpPage=2;else if(hit&(PAD_CIRCLE|PAD_CROSS))helpPage=0;return;}
  if(hit & (PAD_UP|PAD_DOWN)){choice=(choice+(hit & PAD_UP?ITEMS-1:1))%ITEMS;audio_play(SFX_MOVE);}
  if((choice==ITEM_TRAIN_DOCTOR||choice==ITEM_TRAIN_NURSE)&&(hit & (PAD_LEFT|PAD_RIGHT))){int n=choice==ITEM_TRAIN_NURSE;trainingSpecialty[n]=(trainingSpecialty[n]+((hit & PAD_LEFT)?SPECIALTIES-1:1))%SPECIALTIES;audio_play(SFX_MOVE);}
  if(choice==ITEM_RESEARCH && (hit & (PAD_LEFT|PAD_RIGHT))){researchChoice=(researchChoice+((hit & PAD_LEFT)?TECH_COUNT-1:1))%TECH_COUNT;audio_play(SFX_MOVE);}
  if(hit & PAD_CIRCLE)menu=0;
  if(hit & PAD_CROSS)select_item();
  return;
 }
 if(tip>=0 && (hit & PAD_CIRCLE)){tip=-1;tipFrames=0;return;}
 if(bulldozePending){
  if(hit & PAD_CIRCLE){bulldozePending=0;notify(NOTE_CANCELLED);return;}
  if(hit & PAD_CROSS){bulldozePending=0;report(game_sell(),SFX_SELL);return;}
  return;
 }
 if(focus_input(buttons,hit)){
  if(focus_active())layoutMode=0;
  return;
 }
 /* Either shoulder plus D-pad pans. A shoulder by itself orbits;
    this keeps camera movement separate from cursor movement. */
 int pan=(buttons & (PAD_L2|PAD_R2)) && (buttons & (PAD_UP|PAD_DOWN|PAD_LEFT|PAD_RIGHT));
 if(pan&&!layoutMode){
  int sx=((buttons&PAD_RIGHT)?1:0)-((buttons&PAD_LEFT)?1:0);
  int sy=((buttons&PAD_DOWN)?1:0)-((buttons&PAD_UP)?1:0);
  camera_pan(sx,sy);return;
 }
 if(buttons & (PAD_UP|PAD_DOWN|PAD_LEFT|PAD_RIGHT)){
  if(hit & (PAD_UP|PAD_DOWN|PAD_LEFT|PAD_RIGHT)){move_cursor(hit);cursor_repeat=10;}
  else if(cursor_repeat>0)cursor_repeat--;
  else{move_cursor(buttons);cursor_repeat=5;}
 }else cursor_repeat=0;
 /* A shoulder alone orbits; shoulder + D-pad is reserved for panning. */
 int orbit=((buttons & PAD_L2)?1:0)-((buttons & PAD_R2)?1:0);
 camera_rotate(layoutMode?0:orbit);
 if(hit & (PAD_L2|PAD_R2))audio_play(SFX_MOVE);
 if(hit & PAD_SQUARE){camera_zoom();audio_play(SFX_MOVE);}
 if(hit & PAD_R3){layoutMode=!layoutMode;audio_play(SFX_MOVE);return;}
 if(layoutMode){
  if(hit & PAD_L1)layoutTool=(layoutTool+5)%6;
  if(hit & PAD_R1)layoutTool=(layoutTool+1)%6;
  if(hit & PAD_L2)layoutRot=(layoutRot+3)%4;
  if(hit & PAD_R2)layoutRot=(layoutRot+1)%4;
  if(hit & PAD_CROSS)report(game_layout_edit(layoutTool,layoutRot),SFX_BUILD);
  if(hit & PAD_CIRCLE)layoutMode=0;
  return;
 }
 if((buttons & PAD_L1)&&(buttons & PAD_R1)&&(hit & (PAD_L1|PAD_R1))){buildSize=3-buildSize;audio_play(SFX_MOVE);}
 else if(!(buttons & PAD_L1)||!(buttons & PAD_R1)){
  if(hit & PAD_L1){game.mode=(game.mode+6)%7;audio_play(SFX_MOVE);}
  if(hit & PAD_R1){game.mode=(game.mode+1)%7;audio_play(SFX_MOVE);}
 }
 if(hit & PAD_CROSS){
  int repaired=game_repair();
  if(repaired>0){notify(NOTE_REPAIRED);return;}
  if(repaired<0){notify(NOTE_REPAIR_CASH);audio_play(SFX_ERROR);return;}
  report(game_build_size(buildSize),SFX_BUILD);
 }
 if(hit & PAD_CIRCLE){
  if(game.tile[game.py][game.px]){bulldozePending=1;notify(NOTE_CONFIRM);}
  else report(game_sell(),SFX_SELL);
 }
 if(hit & PAD_TRIANGLE){game.paused=!game.paused;audio_play(SFX_MOVE);}
 if(hit & PAD_SELECT){game.fast=!game.fast;audio_play(SFX_MOVE);}
}
static u64 tab_color(int mode){
 return mode==0?col(65,190,170):mode==1?col(80,150,235):mode==2?col(235,170,70):col(125,145,155);
}
static void text(GSGLOBAL *g,int x,int y,const char *s,int size,u64 c){(void)size;label(g,x,y,s,1,Z_HUD,c);}
/* Two Point Hospital-inspired HUD panels, kept inside the existing 640x448 frame. */
static void hud_panel(GSGLOBAL *g,int x,int y,int w,int h,u64 accent){
 rect(g,x,y,w,h,col(105,190,194));
 rect(g,x+2,y+2,w-4,h-4,col(23,53,70));
 rect(g,x+2,y+2,w-4,3,accent);
}
static int hud_current_goal(void){
 int first=game_star_count()*3;
 for(int i=first;i<first+3&&i<9;i++)
  if(game_goal_progress(i)<game_goal_target(i))return i;
 return -1;
}
static void top_bar(GSGLOBAL *g,u64 white){
 u64 green=col(100,225,165),gold=col(255,205,85),cyan=col(95,210,220);
 int stars=game_star_count(),goal=hud_current_goal();

 /* Finance and reputation. */
 hud_panel(g,8,3,164,38,cyan);
 text(g,15,10,"เงินสด",1,white);
 text(g,53,10,"$",1,gold);
 number(g,65,10,game.money,1,green);
 text(g,120,10,"ดาว",1,gold);
 number(g,151,10,stars,1,gold);
 text(g,15,26,"ชื่อเสียง",1,white);
 number(g,91,26,game.reputation,1,game.reputation>=60?green:gold);
 text(g,117,26,"/100",1,white);

 /* Hospital workforce and progress indicators. */
 hud_panel(g,180,3,240,38,col(90,200,180));
 text(g,188,10,"แพทย์",1,white);
 number(g,230,10,game.doctors,1,green);
 text(g,260,10,"พยาบาล",1,white);
 number(g,325,10,game.nurses,1,green);
 text(g,188,26,"รักษาหาย",1,white);
 number(g,269,26,game.treated,1,green);
 text(g,306,26,"วิจัย",1,white);
 number(g,350,26,game.tech,1,gold);
 text(g,379,26,"/12",1,white);

 /* Compact live goal card in the top-right corner. */
 hud_panel(g,428,3,204,38,col(100,185,235));
 text(g,436,10,"เป้าหมาย",1,white);
 text(g,555,10,"ดาว",1,gold);
 number(g,580,10,stars,1,gold);
 text(g,593,10,"/3",1,white);
 if(goal>=0){
  static const char *short_names[9]={
   "สร้างต้อนรับ","รักษาให้หาย","ชื่อเสียง",
   "รักษาให้หาย","ทำวิจัย","ชื่อเสียง",
   "รักษาให้หาย","ทำวิจัย","ชื่อเสียง"
  };
  int value=game_goal_progress(goal),target=game_goal_target(goal);
  text(g,436,23,short_names[goal],1,white);
  number(g,560,23,value,1,green);
  text(g,577,23,"/",1,white);
  number(g,588,23,target,1,white);
  rect(g,436,32,184,5,col(55,78,91));
  if(target>0&&value>0){
   int fill=(value>target?target:value)*184/target;
   if(fill<2)fill=2;
   rect(g,436,32,fill,5,green);
  }
 }else{
  text(g,436,23,"ทำเป้าหมายครบแล้ว",1,green);
  rect(g,436,32,184,5,green);
 }
}
static void hospital_status_bar(GSGLOBAL *g){
 static int ghostWasActive=0;
 int gx,gy,ghost=game_ghost(&gx,&gy);
 u64 white=col(235,245,245),green=col(100,220,170),gold=col(255,205,80),red=col(255,90,75);
 if(ghost&&!ghostWasActive)audio_play(SFX_GHOST);
 ghostWasActive=ghost>0;

 /* A slim information ribbon leaves most of the 3D hospital visible. */
 rect(g,8,43,624,21,col(105,190,194));
 rect(g,10,45,620,17,col(30,65,79));
 text(g,15,50,"คิวตรวจ",1,white);
 number(g,74,50,game_queue_count(2),1,game_queue_count(2)>=3?red:gold);
 text(g,99,50,"คิวรักษา",1,white);
 number(g,170,50,game_queue_count(3),1,game_queue_count(3)>=3?red:gold);
 text(g,190,50,"สะอาด",1,white);
 number(g,235,50,game_cleanliness(),1,game_cleanliness()<55?red:green);
 text(g,265,50,"สบาย",1,white);
 number(g,315,50,game_room_comfort(),1,game_room_comfort()<45?gold:green);
 text(g,355,50,"ผี",1,white);
 text(g,380,50,ghost?"พบ":"ไม่พบ",1,ghost?col(135,245,235):green);
 text(g,440,50,"ไฟ",1,white);
 text(g,465,50,game.outage>0?"ดับ":"ปกติ",1,game.outage>0?red:green);
 text(g,535,50,"ยาก",1,white);
 number(g,570,50,game_difficulty()+1,1,game_difficulty()>=2?red:gold);
}
/* Small procedural icons use the same GS primitives as the HUD. */
static void build_icon(GSGLOBAL *g,int x,int y,int mode){
 u64 ink=col(30,55,68),paper=col(235,245,240),teal=col(85,210,195),
     gold=col(255,200,90),blue=col(110,180,245),green=col(110,205,120);
 switch(mode){
 case 0: /* reception desk */
  rect(g,x+1,y+7,17,10,gold);rect(g,x,y+6,19,3,paper);
  rect(g,x+5,y+1,8,5,blue);rect(g,x+8,y+5,2,2,ink);break;
 case 1: /* clinic */
  rect(g,x+1,y+2,17,16,paper);rect(g,x+7,y+4,5,12,teal);
  rect(g,x+3,y+8,13,4,teal);break;
 case 2: /* ward bed */
  rect(g,x+1,y+3,3,15,paper);rect(g,x+15,y+9,3,9,paper);
  rect(g,x+4,y+8,12,7,blue);rect(g,x+4,y+6,5,3,paper);break;
 case 3: /* staff room chair */
  rect(g,x+3,y+2,13,9,gold);rect(g,x+2,y+10,16,5,gold);
  rect(g,x+4,y+15,3,3,paper);rect(g,x+13,y+15,3,3,paper);break;
 case 4: /* plant */
  rect(g,x+7,y+10,5,5,green);rect(g,x+2,y+3,8,8,green);
  rect(g,x+10,y+1,7,9,teal);rect(g,x+4,y+14,12,4,gold);break;
 case 5: /* bench */
  rect(g,x+1,y+3,17,7,blue);rect(g,x,y+10,19,4,paper);
  rect(g,x+2,y+14,3,4,ink);rect(g,x+14,y+14,3,4,ink);break;
 default: /* lamp */
  rect(g,x+5,y+2,10,7,gold);rect(g,x+8,y+9,4,8,paper);
  rect(g,x+4,y+17,12,2,gold);break;
 }
}
static void bottom_bar(GSGLOBAL *g,u64 white){
 static const char *names[7]={"ต้อนรับ","ตรวจ","รักษา","พัก","ต้นไม้","ม้านั่ง","โคมไฟ"};
 u64 gold=col(255,205,85),edge=col(105,190,194),dark=col(25,43,59),green=col(100,225,165);
 rect(g,0,404,640,44,dark);rect(g,0,404,640,2,edge);
 for(int i=0;i<7;i++){
  int x=5+i*78,selected=i==game.mode;
  rect(g,x,408,74,36,selected?gold:edge);
  rect(g,x+2,410,70,32,selected?tab_color(i):col(42,70,83));
  build_icon(g,x+4,415,i);
  text(g,x+26,414,names[i],1,white);
  int price=build_cost[i]*((buildSize==2&&(i==1||i==2))?4:1);
  text(g,x+26,429,"$",1,gold);
  number(g,x+35,429,price,1,selected?green:white);
 }
 text(g,558,410,"ขนาด",1,white);
 text(g,558,424,buildSize==2?"2X2":"1X1",1,gold);
 text(g,598,424,"L1/R1",1,white);
 if(buildSize==2&&(game.mode==1||game.mode==2)&&game_star_count()<1)
  text(g,510,389,"ต้องมี 1 ดาวก่อน",1,gold);
}
static void menu_panel(GSGLOBAL *g,u64 white){
 static const char *items[ITEMS]={"บันทึกเกม","โหลดเกม","จ้างแพทย์ 200","จ้างพยาบาล 150","เลิกจ้างแพทย์ +100","เลิกจ้างพยาบาล +75","อัปเกรดต้อนรับ","อัปเกรดห้องตรวจ","อัปเกรดห้องรักษา","ฝึกแพทย์","ฝึกพยาบาล","ส่งผู้ป่วยไปรักษาทันที","จ้างภารโรง 250","เริ่มโครงการวิจัย","เพลง","วิธีเล่น","เป้าหมายโรงพยาบาล","กลับเข้าเกม"};
 rect(g,105,45,430,360,col(27,45,62));rect(g,105,45,430,27,col(35,88,96));text(g,125,51,"จัดการโรงพยาบาล",2,white);text(g,345,51,"ความสบาย",1,white);number(g,438,51,game_room_comfort(),1,col(100,220,170));
 text(g,125,68,"แพทย์",1,col(100,210,255));text(g,335,68,"พยาบาล",1,col(100,230,170));
 if(choice==ITEM_RESEARCH){
  rect(g,120,65,400,92,col(38,60,76));
  text(g,130,70,"วิจัย",2,white);number(g,235,70,game.tech,2,col(100,220,170));text(g,265,70,"/12",2,white);
  int t=game.researchTime>0?game.researchProject:researchChoice;
  text(g,130,90,game_research_name(t),2,col(255,205,80));
  text(g,130,108,game_research_unlock(t),1,white);
  int running=game.researchTime>0, total=game_research_duration(game.researchProject);
  if(running){
   text(g,130,121,"กำลังวิจัย / ปิดเมนู",1,white);
   number(g,385,121,game.researchTime,1,col(255,205,80));
   rect(g,130,138,370,8,col(55,75,85));
   if(total>0)rect(g,130,138,370*(total-game.researchTime)/total,8,col(80,220,145));
  }else{
   text(g,130,121,(game.researchMask&(1<<t))?"สำเร็จ":game_research_available(t)?"กากบาท: เริ่ม / ค่าใช้จ่าย":"ล็อก: ต้องทำโครงการก่อนหน้า",1,white);
   number(g,385,121,game_research_cost(t),1,col(255,205,80));
   text(g,130,138,"ซ้าย / ขวา: เลือกโครงการ",1,white);
  }
 }else for(int i=0;i<MAX_STAFF;i++){
  StaffMember *d=&game.doctor_staff[i],*n=&game.nurse_staff[i];int y=80+i*16;
  if(d->active){text(g,125,y,"D",1,white);number(g,134,y,i+1,1,white);text(g,143,y,"F",1,white);number(g,151,y,d->fatigue,1,fatigue_color(d->fatigue));text(g,164,y,"S",1,white);number(g,172,y,d->skill,1,col(100,220,170));text(g,185,y,"H",1,white);number(g,193,y,d->happiness,1,happiness_color(d->happiness));text(g,216,y,"$",1,white);number(g,224,y,d->salary,1,col(255,205,80));text(g,242,y,game_staff_action(d->state),1,white);text(g,278,y,game_specialty_name(0,game.doctor_extra[i].specialty),1,specialty_color(game.doctor_extra[i].specialty));}
  if(n->active){text(g,335,y,"N",1,white);number(g,344,y,i+1,1,white);text(g,353,y,"F",1,white);number(g,361,y,n->fatigue,1,fatigue_color(n->fatigue));text(g,374,y,"S",1,white);number(g,382,y,n->skill,1,col(100,220,170));text(g,395,y,"H",1,white);number(g,403,y,n->happiness,1,happiness_color(n->happiness));text(g,426,y,"$",1,white);number(g,434,y,n->salary,1,col(255,205,80));text(g,452,y,game_staff_action(n->state),1,white);text(g,488,y,game_specialty_name(1,game.nurse_extra[i].specialty),1,specialty_color(game.nurse_extra[i].specialty));}
 }
 text(g,125,155,"ซ้าย/ขวา: เปลี่ยนความชำนาญ",1,white);
 for(int i=0;i<ITEMS;i++){
  int y=166+i*14;rect(g,120,y,400,14,i==choice?col(42,142,126):col(43,63,78));text(g,130,y+3,items[i],1,white);
  if(i>=ITEM_UP_RECEPTION&&i<=ITEM_UP_WARD){int room=i-ITEM_UP_RECEPTION;if(game.level[room]>=MAX_LEVEL)text(g,330,y+4,"เต็ม",1,white);else{number(g,310,y+4,game_upgrade_money(room),1,col(80,220,145));number(g,360,y+4,game_upgrade_research(room),1,col(255,205,80));text(g,385,y+4,"วิจัย",1,white);}}
  if(i==ITEM_TRAIN_DOCTOR||i==ITEM_TRAIN_NURSE){int n=i==ITEM_TRAIN_NURSE;int cost=n?BALANCE_NURSE_TRAINING_COST:BALANCE_DOCTOR_TRAINING_COST;number(g,285,y+3,cost,1,col(255,205,80));text(g,350,y+3,game_specialty_name(n,trainingSpecialty[n]),1,specialty_color(trainingSpecialty[n]));}
  if(i==ITEM_RESEARCH){if(game.researchTime>0){text(g,390,y+4,"เหลือ",1,white);number(g,425,y+4,game.researchTime,1,col(255,205,80));}else if(game.tech>=TECH_COUNT)text(g,390,y+4,"สำเร็จ",1,white);else text(g,390,y+4,"เลือก",1,white);}
  if(i==ITEM_MUSIC)text(g,330,y+4,audio_music()?"เปิด":"ปิด",1,white);if(i==ITEM_JANITOR)number(g,390,y+4,game.janitors,1,col(100,220,170));
 }
}
static void disease_legend(GSGLOBAL *g){
 static const int colors[DISEASES][3]={{80,195,140},{85,155,235},{175,115,225},{235,85,85},{245,175,55},{75,205,205}};
 static const char *names[DISEASES]={"ทั่วไป","คิ้วดก","พิกเซล","วิกฤต","สมองเด้ง","แสงจันทร์"};
 rect(g,0,384,640,22,col(35,55,70));
 for(int i=0;i<DISEASES;i++){
  int x=7+i*106;
  rect(g,x,391,9,9,col(colors[i][0],colors[i][1],colors[i][2]));
  text(g,x+13,390,names[i],2,col(235,245,245));
 }
}
void ui_draw(GSGLOBAL *g){
 if(lastTech>=0 && game.tech>lastTech)notify(NOTE_RESEARCH_DONE);lastTech=game.tech;
 static const char *events[]={"","ไฟฟ้าขัดข้อง","ผู้ป่วยเข้ามาพร้อมกัน","ผู้ป่วยพิเศษมาถึง","อุปกรณ์ชำรุด","ชื่อเสียงเพิ่มขึ้น","ไฟฟ้ากลับมาแล้ว","โรงพยาบาลเต็ม","","","","","","","ได้รับเงินสนับสนุน / จ่ายเงินเดือนแล้ว","เงินจ่ายเดือนไม่เพียงพอ","ได้รับดาว 1: +300","ได้รับดาว 2: +600","ได้รับดาว 3: +1000","ผ่านเหตุฉุกเฉิน: +250","หมดเวลาเหตุฉุกเฉิน"};
 u64 white=col(235,245,245);
 top_bar(g,white);
 hospital_status_bar(g);
 disease_legend(g);
 bottom_bar(g,white);
 if(!menu && focus_active())focus_panel(g);
 if(!menu && !layoutMode && !focus_active()){
  int cost=0;ActionResult a=game_build_preview(buildSize,&cost);
  u64 green=col(100,225,165),red=col(255,100,85),gold=col(255,205,85);
  hud_panel(g,8,340,300,40,a==ACT_OK?green:red);
  text(g,16,348,a==ACT_OK?"วางได้":a==ACT_NO_MONEY?"เงินไม่พอ":a==ACT_NEED_STAR?"ต้องมี 1 ดาว":a==ACT_NEED_CLINIC?"ต้องสร้างห้องก่อน":a==ACT_PATIENT_HERE?"ผู้ป่วยขวาง":"พื้นที่ใช้ไม่ได้",1,a==ACT_OK?green:red);
  text(g,16,365,"ราคา",1,white);number(g,54,365,cost,1,gold);
  text(g,112,365,"เงินคงเหลือ",1,white);
  if(game.money>=cost)number(g,205,365,game.money-cost,1,green);
  else {text(g,205,365,"ขาด",1,red);number(g,240,365,cost-game.money,1,red);}
 }
 if(layoutMode&&!menu){
  static const char *tools[6]={"ลบ","เตียงบริการ","ต้นไม้","ม้านั่ง","โคมไฟ","ประตู"};
  static const char *dirs[4]={"N","E","S","W"};
  u64 gold=col(255,205,85),teal=col(95,210,220);
  hud_panel(g,70,70,500,78,teal);
  text(g,82,77,"จัดห้อง",1,teal);
  text(g,190,77,tools[layoutTool],1,gold);
  text(g,355,77,"ทิศ",1,white);
  text(g,395,77,dirs[layoutRot],1,gold);
  for(int i=0;i<6;i++){
   int x=82+i*80;
   rect(g,x,96,76,23,i==layoutTool?gold:col(75,125,140));
   rect(g,x+2,98,72,19,i==layoutTool?col(80,100,90):col(35,65,78));
   text(g,x+5,103,tools[i],1,white);
  }
  text(g,82,130,"L1/R1 เลือก   L2/R2 หมุน   X วาง   O ออก",1,white);
  if(game_layout_big(game.px,game.py)){
   int ax,ay,services=0,doors=0;game_room_anchor(game.px,game.py,&ax,&ay);
   for(int y=ay;y<ay+2;y++)for(int x=ax;x<ax+2;x++){
    services+=game.furniture[y][x]==1;doors+=game.door[y][x]!=0;
   }
   ActionResult preview=game_layout_preview(layoutTool,layoutRot);
   hud_panel(g,70,151,390,48,preview==ACT_OK?teal:gold);
   text(g,82,159,"จุดบริการ",1,white);number(g,150,159,services,1,services?teal:gold);
   text(g,170,159,"ประตู",1,white);number(g,218,159,doors,1,doors?teal:gold);
   if(!services||!doors)text(g,82,176,!services&&!doors?"ขาดจุดบริการและประตู":!services?"ขาดจุดบริการ":"ขาดประตู",1,gold);
   else text(g,82,176,preview==ACT_OK?"วางได้":preview==ACT_PATIENT_HERE?"มีผู้ป่วยอยู่ในห้อง":"วางไม่ได้: ตรวจทางเดินและประตู",1,preview==ACT_OK?teal:gold);
  }
 }
 if(!menu && game.emergencyResult==1){
  rect(g,8,68,150,20,col(75,55,45));
  text(g,14,73,"เหตุฉุกเฉิน",1,col(255,205,80));
  number(g,77,73,game_emergency_progress(),1,white);text(g,87,73,"/3",1,white);
  number(g,116,73,game.emergencyTime,1,white);
 }
 if(menu)menu_panel(g,white);
 if(menu && helpPage==1){
  rect(g,105,45,430,360,col(32,49,65));
  text(g,130,65,"วิธีเล่นเบื้องต้น",2,white);
  text(g,130,105,"1. สร้างจุดต้อนรับเพื่อรับผู้ป่วย",2,white);
  text(g,130,145,"2. สร้างห้องตรวจ ให้แพทย์วินิจฉัยโรค",2,white);
  text(g,130,185,"3. สร้างห้องรักษา ให้พยาบาลดูแลผู้ป่วย",2,white);
  text(g,130,225,"4. ใช้เมนูเพื่อส่งผู้ป่วยไปรักษาทันทีได้",2,white);
  text(g,130,265,"5. วิจัย อัปเกรด และขยายโรงพยาบาล",2,white);
  text(g,130,305,"L3: กล้องติดตามผู้ป่วย/แพทย์",2,white);
  text(g,130,360,"กากบาท / วงกลม: กลับ",2,col(100,220,170));
 }
 if(menu && helpPage==2){
  int stars=game_star_count();
  u64 gold=col(255,205,80),green=col(100,220,170);
  rect(g,105,45,430,360,col(32,49,65));
  text(g,130,62,"เป้าหมายโรงพยาบาล",2,white);
  text(g,365,62,"ดาว",2,white);number(g,430,62,stars,2,gold);
  for(int tier=0;tier<3;tier++){
   int y=96+tier*88;
   text(g,130,y,tier<stars?"สำเร็จ":tier==stars?"ระดับปัจจุบัน":"ยังไม่ปลดล็อก",2,tier<stars?green:tier==stars?gold:white);
   number(g,320,y,tier+1,2,gold);
   for(int j=0;j<3;j++){
    int goal=tier*3+j, v=game_goal_progress(goal), target=game_goal_target(goal);
    int yy=y+20+j*18;
    text(g,140,yy,game_goal_name(goal),1,white);
    number(g,320,yy,v,1,v>=target?green:gold);
    text(g,355,yy,"/",1,white);number(g,370,yy,target,1,white);
    rect(g,405,yy,90,8,col(55,75,85));
    if(v>0)rect(g,405,yy,90*(v>target?target:v)/target,8,v>=target?green:gold);
   }
  }
  text(g,130,345,"จำนวนบุคลากรสูงสุดต่อประเภท",1,white);number(g,300,345,game_staff_limit(),1,gold);
  text(g,130,370,"ขวา: สถิติการเล่น / กากบาท: กลับ",2,green);
 }
 if(menu && helpPage==3){
  const BalanceTelemetry *t=balance_telemetry_get();
  u64 green=col(100,220,170),gold=col(255,205,80),red=col(255,110,90);
  rect(g,105,45,430,360,col(32,49,65));
  text(g,130,62,"สถิติสมดุลการเล่น",2,white);
  text(g,130,82,"สถิติรอบปัจจุบัน / เริ่มใหม่เมื่อเริ่มเกมใหม่",1,col(165,195,210));
  text(g,130,112,"ผู้ป่วยเข้า",2,white);number(g,260,112,t->arrivals,2,green);
  text(g,330,112,"รักษาหาย",2,white);number(g,420,112,t->cures,2,green);
  text(g,130,140,"ผู้ป่วยกลับ",2,white);number(g,260,140,t->escapes,2,t->escapes?red:green);
  text(g,330,140,"ผู้ป่วยสูงสุด",2,white);number(g,455,140,t->peakPatients,2,gold);
  text(g,130,176,"คิวตรวจสูงสุด",2,white);number(g,330,176,t->peakClinicQueue,2,t->peakClinicQueue>=3?red:gold);
  text(g,130,204,"คิวรักษาสูงสุด",2,white);number(g,330,204,t->peakWardQueue,2,t->peakWardQueue>=3?red:gold);
  text(g,130,232,"ความล้าสูงสุด",2,white);number(g,330,232,t->peakFatigue,2,t->peakFatigue>=75?red:gold);
  text(g,130,260,"จ่ายเงินเดือนไม่ครบ",2,white);number(g,330,260,t->payrollShortfalls,2,t->payrollShortfalls?red:green);
  text(g,130,288,"ช่วงเงินต่ำกว่า 100",2,white);number(g,360,288,t->lowCashTicks,2,t->lowCashTicks?gold:green);
  text(g,130,316,"ช่วงเวลาที่ผีปรากฏ",2,white);number(g,330,316,t->ghostTicks,2,col(150,235,235));
  text(g,130,344,"วิจัย / ดาว",2,white);number(g,330,344,t->researchCompletions,2,green);text(g,365,344,"/",2,white);number(g,390,344,t->starsEarned,2,gold);
  text(g,130,374,"ซ้าย: เป้าหมาย   O / X: กลับ",2,green);
 }
 if(!menu && game.eventNotice>0&&game.eventNoticeTime>0){rect(g,170,68,405,20,col(75,55,45));if(game.eventNotice>=8&&game.eventNotice<8+DISEASES)text(g,180,73,game_disease_announcement(game.eventNotice-8),1,white);else if(game.eventNotice<8)text(g,180,73,events[game.eventNotice],1,white);else if(game.eventNotice>=14&&game.eventNotice<=20)text(g,180,73,events[game.eventNotice],1,white);}
  if(!menu && (game_queue_count(2)>=3||game_queue_count(3)>=3)){rect(g,65,92,510,20,col(105,55,35));text(g,78,97,game_queue_count(2)>=3?"ห้องตรวจมีคิวมากเกินไป: เพิ่มจุดตรวจ":"ห้องรักษามีคิวมากเกินไป: เพิ่มจุดรักษา",1,col(255,225,170));}
  else if(!menu && game_cleanliness()<55){rect(g,65,92,510,20,col(95,65,35));text(g,78,97,"โรงพยาบาลสกปรก: ความพึงพอใจและคุณภาพลดลง",1,col(255,225,170));}
  else if(!menu && game_ghost(0,0)>0){rect(g,65,92,510,20,col(55,75,90));text(g,78,97,"มีผีอยู่ใกล้: ความสุขของผู้ป่วยและบุคลากรอาจลดลง",1,col(165,245,235));}
 /* Non-blocking, one-shot tips. Timers use frames, not simulation speed. */
 if(!menu && !game.paused){
  if(tipFrames>0 && --tipFrames==0)tip=-1;
  if(tip<0 && game.tick<450){
   int next=-1;
   if(!(game.seenTips&1) && game_room_count(1)==0)next=0;
   else if(!(game.seenTips&2) && game_room_count(1)>0 && game_room_count(2)==0)next=1;
   else if(!(game.seenTips&4) && (game_queue_count(2)>=2||game_queue_count(3)>=2))next=2;
   else if(!(game.seenTips&8)){for(int i=0;i<MAX_PAT;i++)if(game.pat[i].active && game.pat[i].patience<50){next=3;break;}}
   if(next>=0){tip=next;tipFrames=300;game.seenTips|=1<<next;}
  }
  if(tip>=0){
   static const char *tips[]={"คำแนะนำ: สร้างจุดต้อนรับก่อน","คำแนะนำ: สร้างห้องตรวจหลังจุดต้อนรับ","คำแนะนำ: คิวยาวขึ้น ลองจ้างบุคลากร","คำแนะนำ: ระวังผู้ป่วยหมดความอดทน"};
   rect(g,115,122,410,24,col(35,65,78));text(g,125,129,tips[tip],2,white);
   text(g,472,129,"O: ปิด",1,white);
  }
 }
 if(note_time>0){
  note_time--;
  int y=menu?45:354;
  rect(g,160,y,320,26,col(35,55,70));
  text(g,180,y+8,notes[note],2,white);
 }
}

int ui_build_size(void){return buildSize;}
