#include "game.h"
#include "sim.h"
#include "render.h"
static u64 col(int r,int g,int b){return GS_SETREG_RGBAQ(r,g,b,0x80,0);}
static float vx(float x){return worldDraw?320+(x-cameraX)*cameraZoom:x;}
static float vy(float y){return worldDraw?215+(y-cameraY)*cameraZoom:y;}
static void rect(GSGLOBAL *g,float x,float y,float w,float h,u64 c){gsKit_prim_sprite(g,vx(x),vy(y),vx(x+w),vy(y+h),1,c);}
static void tri(GSGLOBAL *g,float a,float b,float c,float d,float e,float f,u64 k){gsKit_prim_triangle(g,vx(a),vy(b),vx(c),vy(d),vx(e),vy(f),1,k);}
static void quad(GSGLOBAL *g,float x,float y,float w,float h,u64 c){
 tri(g,x,y,x+w,y+h,x,y+2*h,c);tri(g,x,y,x,y+2*h,x-w,y+h,c);
}
/* Rotate the grid around its center; projection and depth share the same coordinates. */
static void viewgrid(int x,int y,float *u,float *v){
 float dx=x-(W-1)*0.5f,dy=y-(H-1)*0.5f;
 switch(viewRot){
 case 1:*u=-dy;*v=dx;break;
 case 2:*u=-dx;*v=-dy;break;
 case 3:*u=dy;*v=-dx;break;
 default:*u=dx;*v=dy;break;
 }
}
static float sx(int x,int y){float u,v;viewgrid(x,y,&u,&v);return 352+(u-v)*16;}
static float sy(int x,int y){float u,v;viewgrid(x,y,&u,&v);return 186.5f+(u+v)*9;}
static int depth(int x,int y){
 float u,v;viewgrid(x,y,&u,&v);return (int)(u+v+30);
}
static u64 roomcol(int t){return t==1?col(65,190,170):t==2?col(80,150,235):t==3?col(235,170,70):col(125,145,155);}
/* Small original pixel-art actors and furniture, drawn with GS primitives. */
static void actor(GSGLOBAL *g,float a,float b,int role,int stride,int variant){
 static const int skins[5][3]={{222,168,122},{188,128,91},{235,190,150},{145,94,67},{210,150,112}};
 static const int hairs[5][3]={{62,47,43},{35,30,28},{115,75,42},{185,145,75},{75,65,55}};
 int v=variant%5;
 u64 skin=col(skins[v][0],skins[v][1],skins[v][2]);
 u64 hair=col(hairs[v][0],hairs[v][1],hairs[v][2]);
 u64 shirt=role==1?col(240,245,240):role==2?col(75,190,180):col(220,145,75);
 int phase=stride%3;
 int left=phase==0?0:(phase==1?2:-2),right=-left;
 /* Soft, compact ground shadow; leg offsets alternate across three frames. */
 quad(g,a,b-1,6,2,col(65,75,78));
 rect(g,a-4,b-5+left,3,6-(left>0?1:0),col(47,61,76));
 rect(g,a+1,b-5+right,3,6-(right>0?1:0),col(47,61,76));
 rect(g,a-5,b-13,10,9,shirt);
 rect(g,a+3,b-12,2,8,role==0?col(180,110,55):col(155,185,185));
 rect(g,a-7,b-12+right,2,7,shirt);rect(g,a+5,b-12+left,2,7,shirt);
 rect(g,a-7,b-6+right,2,2,skin);rect(g,a+5,b-6+left,2,2,skin);
 rect(g,a-4,b-21,8,8,skin);rect(g,a-4,b-22,8,3,hair);
 rect(g,a-2,b-17,1,1,hair);rect(g,a+2,b-17,1,1,hair);
 if(role==1){rect(g,a-2,b-12,1,4,col(65,145,170));rect(g,a+1,b-12,1,4,col(65,145,170));}
 if(role==2){rect(g,a-4,b-23,8,3,col(240,245,240));rect(g,a-1,b-23,2,2,col(215,80,80));}
}
/* Isometric solid furniture: projected top and two visible sides. */
static void solid(GSGLOBAL *g,float a,float b,float w,float d,float h,u64 top,u64 left,u64 right){
 float lx=a-w,ly=b-w*0.5f,rx=a+d,ry=b-d*0.5f;
 float fx=a+d-w,fy=b-(w+d)*0.5f;
 /* a,b is the back corner at floor level; positive height goes upward. */
 tri(g,lx,ly-h,fx,fy-h,fx,fy,left);
 tri(g,lx,ly-h,fx,fy,lx,ly,left);
 tri(g,fx,fy-h,rx,ry-h,rx,ry,right);
 tri(g,fx,fy-h,rx,ry,fx,fy,right);
 tri(g,a,b-h,lx,ly-h,fx,fy-h,top);
 tri(g,a,b-h,fx,fy-h,rx,ry-h,top);
}
#include "bed_model.h"
static void draw_bed_model(GSGLOBAL *g,float a,float b){
 const BedTri *mesh=bedViews[viewRot&3];
 for(int i=0;i<bedCounts[viewRot&3];i++){
  const BedTri *t=&mesh[i];
  tri(g,a+t->x[0]*0.25f,b+t->y[0]*0.25f,
        a+t->x[1]*0.25f,b+t->y[1]*0.25f,
        a+t->x[2]*0.25f,b+t->y[2]*0.25f,col(t->r,t->g,t->b));
 }
}
static void furniture(GSGLOBAL *g,float a,float b,int t){
 u64 metal=col(90,110,125), light=col(205,220,225), shade=col(125,150,165);
 if(t==1){
  solid(g,a,b+3,10,10,8,col(225,185,135),col(137,89,60),col(170,115,75));
  solid(g,a,b-5,3,3,5,col(110,155,175),col(55,80,95),metal);
 }else if(t==2){
  solid(g,a,b+3,11,8,5,light,metal,shade);
  solid(g,a-4,b-3,5,6,2,col(130,205,200),col(75,150,150),shade);
 }else if(t==3){
  draw_bed_model(g,a,b);
 }
}
static void room(GSGLOBAL *g,int x,int y,int t){
 float a=sx(x,y),b=sy(x,y);
 u64 floor=t==1?col(125,205,185):t==2?col(140,185,220):t==3?col(225,195,140):col(205,215,205);
 quad(g,a,b,15,8,floor);
 if(t==4)return;
 /* Back walls only, leaving the front of each room open. */
 int h=t==1?15:t==2?19:17;
 u64 wall=t==1?col(150,205,195):t==2?col(165,195,220):col(220,195,160);
 /* Room-specific roof trim makes adjacent rooms easier to distinguish. */
 u64 roof=t==1?col(75,175,155):t==2?col(75,125,205):col(215,145,55);
 u64 edge=col(235,240,225),trim=roomcol(t);
 tri(g,a-15,b+8,a,b,a,b-h,wall);
 tri(g,a-15,b+8,a,b-h,a-15,b+8-h,wall);
 tri(g,a,b,a+15,b+8,a+15,b+8-h,wall);
 tri(g,a,b,a+15,b+8-h,a,b-h,wall);
 tri(g,a-15,b+8-h,a,b-h,a,b-h-2,edge);
 tri(g,a-15,b+8-h,a,b-h-2,a-15,b+8-h-2,edge);
 tri(g,a,b-h,a+15,b+8-h,a+15,b+8-h-2,edge);
 tri(g,a,b-h,a+15,b+8-h-2,a,b-h-2,edge);
 tri(g,a-15,b+8-h-2,a,b-h-2,a,b-h-5,roof);
 tri(g,a-15,b+8-h-2,a,b-h-5,a-15,b+8-h-5,roof);
 tri(g,a,b-h-2,a+15,b+8-h-2,a+15,b+8-h-5,roof);
 tri(g,a,b-h-2,a+15,b+8-h-5,a,b-h-5,roof);
 /* Small inset window on the back wall. */
 if(t==2 || t==3){
  tri(g,a+3,b-h+5,a+11,b-h+9,a+11,b-h+15,col(105,165,200));
  tri(g,a+3,b-h+5,a+11,b-h+15,a+3,b-h+11,col(105,165,200));
 }else{
  rect(g,a-3,b-h+3,6,6,edge);
  rect(g,a-1,b-h+4,2,4,trim);rect(g,a-2,b-h+5,4,2,trim);
 }
}
/* Compact 3x5 pixel font, 0-9 then A-Z. */
static const unsigned short font[]={
 0x7b6f,0x2492,0x73e7,0x73cf,0x5bc9,0x79cf,0x79ef,0x7249,0x7bef,0x7bcf,
 0x2bed,0x6bae,0x7927,0x6b6e,0x79e7,0x79e4,0x796f,0x5bed,0x7497,0x124e,
 0x5bad,0x4927,0x5fed,0x5f6d,0x7b6f,0x7be4,0x7b7b,0x7bad,0x79cf,0x7492,
 0x5b6f,0x5b6a,0x5bfd,0x5aad,0x5a92,0x72a7};
static void label(GSGLOBAL *g,int x,int y,const char *s,int scale,u64 c){
 for(;*s;s++,x+=4*scale){
  int n=*s>='0'&&*s<='9'?*s-'0':*s>='A'&&*s<='Z'?*s-'A'+10:-1;
  if(n<0)continue;
  unsigned short bits=font[n];
  for(int r=0;r<5;r++)for(int k=0;k<3;k++)
   if(bits & (1<<(14-r*3-k)))rect(g,x+k*scale,y+r*scale,scale,scale,c);
 }
}
static void number(GSGLOBAL *g,int x,int y,int n,int scale,u64 c){
 char s[12];int i=0; if(n<0)n=0;
 do{s[i++]='0'+n%10;n/=10;}while(n && i<10);
 for(int j=0;j<i/2;j++){char t=s[j];s[j]=s[i-1-j];s[i-1-j]=t;}s[i]=0;label(g,x,y,s,scale,c);
}

void render_frame(GSGLOBAL *g){
  gsKit_clear(g,col(26,42,54));
  float targetX=320.0f,targetY=215.0f;
  if(zoomLevel>=2){targetX=sx(px,py)+cameraPanX;targetY=sy(px,py)+8+cameraPanY;}
  else {targetX+=cameraPanX;targetY+=cameraPanY;}
  cameraX+=(targetX-cameraX)*0.18f;cameraY+=(targetY-cameraY)*0.18f;
  cameraZoom+=(zoomScale[zoomLevel]-cameraZoom)*0.18f;
  worldDraw=1;
  for(int d=0;d<61;d++)for(int y=0;y<H;y++)for(int x=0;x<W;x++){
   if(depth(x,y)!=d)continue;
   float a=sx(x,y),b=sy(x,y);
   quad(g,a,b,15,8,col(180,205,195));
   if(tile[y][x]){
    room(g,x,y,tile[y][x]);
    if(broken[y][x]){rect(g,a-4,b-16,8,8,col(220,65,55));label(g,(int)a-2,(int)b-15,"X",1,col(255,255,255));}
    if(tile[y][x]>=1 && tile[y][x]<=3){
     int waiting=waiting_for_room(x,y);
     if(waiting>=2){
      rect(g,a+4,b-28,15,10,col(35,55,70));
      number(g,(int)a+7,(int)b-26,waiting,1,col(255,225,100));
     }
    }
    if(furn[y][x])furniture(g,a,b+10,furn[y][x]);
    if(heldFurniture && x==px && y==py && tile[y][x]==4)furniture(g,a,b+10,heldFurniture);
    if(tile[y][x]==1 && nurses>0)actor(g,a-10,b+4,2,(tick+x+y)%3,(x+y)%5);
    if(tile[y][x]==2 && doctors>0)actor(g,a-10,b+4,1,(tick+x+y+1)%3,(x*2+y)%5);
    if(tile[y][x]==3 && nurses>0)actor(g,a-10,b+4,2,(tick+x+y)%3,(x+y+2)%5);
   }
   if(x==px && y==py){
    int invalid=bulldozePending?demolish_error(x,y):(!heldFurniture && build_error(x,y,mode));
    quad(g,a,b+4,10,5,invalid?col(240,65,65):bulldozePending?col(245,135,55):col(255,235,80));
   }
   for(int i=0;i<MAX_PAT;i++)if(pat[i].active && pat[i].x==x && pat[i].y==y){
    float off=(i%3-1)*4;
    actor(g,a+off,b+7,0,(tick+i)%3,(i*3+pat[i].ticket)%5);
    int disease=pat[i].disease;
    u64 dc=disease==0?col(75,210,115):disease==1?col(75,165,245):disease==2?col(245,170,55):col(235,65,75);
    rect(g,a+off-3,b-22,7,5,dc);
    if(pat[i].vip)rect(g,a+off-2,b-28,5,4,col(255,210,45));
    if(pat[i].wealth)rect(g,a+off+4,b-22,2,3,col(255,215,65));
    for(int k=0;k<pat[i].severity;k++)rect(g,a+off-3+k*2,b-16,1,2,dc);
    /* Treatment progress: stage 1 = clinic, stage 2 = ward. */
    if(pat[i].stage==1 || pat[i].stage==2){
     int duration=pat[i].stage==1?4+disease*2+(pat[i].severity-1):5+disease*3+(pat[i].severity-1)*2;
     duration-=levels[1];if(duration<1)duration=1;
     int pct=pat[i].wait*100/duration;if(pct>100)pct=100;
     rect(g,a+off-7,b-36,14,3,col(35,45,55));
     rect(g,a+off-6,b-35,12*pct/100,1,col(75,220,145));
    }
   }
  }
  {float a=sx(0,H-1),b=sy(0,H-1);
   quad(g,a,b+2,7,3,entrance_blocked()?col(220,80,70):col(65,220,125));
  }
  worldDraw=0;
  u64 white=col(235,245,245);
  rect(g,0,0,640,42,col(35,55,70));
  label(g,12,8,"CASH",2,white);number(g,55,8,money,2,col(80,220,145));
  label(g,155,8,"DOC",2,white);number(g,185,8,doctors,2,white);label(g,215,8,"NURSE",2,white);number(g,260,8,nurses,2,white);
  label(g,300,8,"CURED",2,white);number(g,350,8,treated,2,white);
  label(g,425,8,heldFurniture?"MOVE ITEM":paused?"PAUSE":fast?"FAST":"PLAY",2,white);
  
  label(g,480,28,"DFAT",1,white);number(g,500,28,avgfat(docFat,doctors),1,white);label(g,535,28,"NFAT",1,white);number(g,555,28,avgfat(nurseFat,nurses),1,white);
  label(g,12,28,"L2+D PAD PAN",1,white);label(g,95,28,"L2 R2 ZOOM",1,white);label(g,72,28,"R2 L1 R1 ROT",1,white);label(g,145,28,"ZOOM",1,white);number(g,170,28,(int)(zoomScale[zoomLevel]*100),1,white);number(g,195,28,viewRot*90,1,white);
  rect(g,0,386,300,24,col(35,55,70));
  if(paused || menu)label(g,8,393,"SIM PAUSED",2,white);
  else if(!roomcount(1))label(g,8,393,"BUILD RECEPTION",2,white);
  else if(entrance_blocked())label(g,8,393,"ENTRANCE BLOCKED",2,white);
  else if(!reception_reachable())label(g,8,393,"NO PATH TO RECEPTION",2,white);
  else {label(g,8,393,"PATIENTS",2,white);number(g,80,393,active_patients(),2,white);}
  label(g,405,28,"REP",2,white);number(g,435,28,reputation,2,reputation<30?col(245,90,80):reputation<70?col(245,190,75):col(80,220,145));
  label(g,420,393,"LEFT",2,white);number(g,465,393,angry,2,white);
  rect(g,0,410,640,38,col(35,55,70));
  const char *names[7]={"RECEPTION","CLINIC","WARD","FLOOR","DESK","TABLE","BED"};
  for(int i=0;i<7;i++){
   int x=4+i*82;rect(g,x,416,78,25,i==mode?col(45,125,120):col(55,75,85));
   label(g,x+3,422,names[i],2,white);
  }
  number(g,583,422,cost[mode],2,white);

  if(menu==1){
   rect(g,175,90,290,260,col(32,49,65));label(g,195,95,"HOSPITAL MENU",3,white);
   const char *items[8]={"SAVE GAME","LOAD GAME","HIRE DOCTOR 200","HIRE NURSE 150","FIRE DOCTOR 100","FIRE NURSE 75","RESEARCH","RESUME"};
   for(int i=0;i<8;i++){rect(g,190,112+i*25,260,23,i==choice?col(45,125,120):col(52,72,88));label(g,205,117+i*25,items[i],2,white);}
   label(g,195,320,"DOC FAT",1,white);number(g,235,320,avgfat(docFat,doctors),1,white);label(g,300,320,"NURSE FAT",1,white);number(g,355,320,avgfat(nurseFat,nurses),1,white);
  }
  if(menu==2){
   const char *names[5]={"PATIENT SPEED","TREATMENT SPEED","PATIENT FLOW","BETTER REWARDS","BACK"};
   rect(g,140,70,360,300,col(32,49,65));label(g,160,80,"RESEARCH",3,white);
   for(int i=0;i<5;i++){int y=110+i*35;rect(g,155,y,330,30,i==choice?col(45,125,120):col(52,72,88));label(g,165,y+8,names[i],2,white);
    if(i<4){label(g,330,y+8,"LV",2,white);number(g,350,y+8,levels[i],2,white);if(levels[i]<3)number(g,400,y+8,researchCost[i]*(levels[i]+1),2,white);else label(g,400,y+8,"MAX",2,white);}
   }
   if(researchId>=0){int total=researchDuration[researchId]*(levels[researchId]+1);label(g,160,295,"RESEARCHING",2,white);rect(g,160,315,300,12,col(55,75,85));rect(g,160,315,300*(total-researchLeft)/total,12,col(80,220,145));}
   else label(g,160,295,"X START  O BACK",2,white);
  }
  if(outage>0){rect(g,0,42,640,20,col(75,45,40));label(g,12,47,"POWER OUTAGE",2,white);number(g,135,47,(outage+4)/5,2,white);}
  if(eventNoticeTime>0){const char *ev[]={"","POWER OUTAGE","PATIENT INFLUX","VIP PATIENT","EQUIPMENT FAILURE","GOOD REVIEW REP 3","POWER RESTORED","INFLUX ENDED","VIP TREATED","ROOM REPAIRED","REVIEW APPLIED"};
   rect(g,155,64,330,24,col(35,55,70));label(g,170,70,ev[eventNotice],2,white);}
  if(bulldozePending){rect(g,125,350,390,36,col(130,45,40));label(g,140,360,"BULLDOZE X YES O NO",2,white);}
  if(noticeTime>0){rect(g,160,365,320,30,notice>=16?col(130,45,40):col(35,55,70));label(g,170,373,notice==16?"BUILD RECEPTION FIRST":notice==17?"PATIENT USING TILE":notice==18?"KEEP LAST RECEPTION":notice==19?"INVALID TILE":notice==20?"NOT ENOUGH CASH":notice==1?"SAVED":notice==2?"LOADED":notice==4?"HIRED":notice==5?"BUILD CLINIC FIRST":notice==6?"PLACE ITEM FIRST":notice==7?"ITEM PICKED UP":notice==8?"SPACE UNAVAILABLE":notice==9?"ITEM PLACED":notice==10?"ROOM PENALTY":notice==11?"NEED 100":notice==12?"RESEARCH STARTED":notice==13?"CANNOT RESEARCH":notice==14?"RESEARCH COMPLETE":"CARD ERROR",2,white);}
    gsKit_queue_exec(g);gsKit_sync_flip(g);gsKit_TexManager_nextFrame(g);
}
