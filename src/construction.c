/* Hospital map geometry, room layouts and construction actions. */
#include <string.h>
#include "game.h"
#include "construction.h"
#include "patient.h"
#include "audio.h"

int game_layout_big(int x,int y){
 int ax,ay,t=game_room_anchor(x,y,&ax,&ay);
 return (t==2||t==3)&&ax+1<W&&game.tile[ay][ax+1]==t+5;
}
static void layout_default(int x,int y){
 game.furniture[y][x]=1;game.rotation[y][x]=0;
 game.furniture[y+1][x+1]=1;game.rotation[y+1][x+1]=0;
 game.door[y+1][x]=4;
}
void game_layout_defaults(void){
 memset(game.furniture,0,sizeof(game.furniture));memset(game.rotation,0,sizeof(game.rotation));memset(game.door,0,sizeof(game.door));
 for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(game_layout_big(x,y)){
  int ax,ay;game_room_anchor(x,y,&ax,&ay);
  if(x==ax&&y==ay)layout_default(x,y);
 }
}
int service_type(int x,int y){
 int ax,ay,t=game_room_anchor(x,y,&ax,&ay);
 if(!t)return 0;
 if(game_layout_big(x,y))return game.furniture[y][x]==1?t:0;
 return x==ax&&y==ay?t:0;
}
int floor_tile(int x,int y){
 int t=game.tile[y][x];
 return t==0||t==4||(game_layout_big(x,y)&&game.furniture[y][x]==0);
}
int can_cross(int x,int y,int nx,int ny){
 int ax,ay,bx,by;
 int a=game_room_anchor(x,y,&ax,&ay),b=game_room_anchor(nx,ny,&bx,&by);
 int bigA=game_layout_big(x,y),bigB=game_layout_big(nx,ny);
 if(bigA&&bigB&&ax==bx&&ay==by)return 1;
 int dir=nx>x?2:nx<x?4:ny>y?3:1;
 if(bigA&&game.door[y][x]!=dir)return 0;
 if(bigB&&game.door[ny][nx]!=((dir+1)%4+1))return 0;
 return 1;
}

const int build_cost[7]={100,250,350,25,40,55,65};
static int layout_valid(int ax,int ay){
 int dx4[4]={0,1,0,-1},dy4[4]={-1,0,1,0};
 int doorX=-1,doorY=-1,doors=0,empty=0,services=0;
 for(int y=ay;y<ay+2;y++)for(int x=ax;x<ax+2;x++){
  int d=game.door[y][x],f=game.furniture[y][x];
  if(!f)empty++;if(f==1)services++;
  if(d){int nx=x+dx4[d-1],ny=y+dy4[d-1];
   if(f||nx<0||nx>=W||ny<0||ny>=H||game_room_anchor(nx,ny,0,0)||!floor_tile(nx,ny))return 0;
   doorX=x;doorY=y;doors++;
  }
 }
 if(doors!=1||services<1||services>2)return 0;
 int seen[2][2]={{0}},qx[4],qy[4],head=0,tail=0;
 qx[tail]=doorX;qy[tail++]=doorY;seen[doorY-ay][doorX-ax]=1;
 while(head<tail){int x=qx[head],y=qy[head++];
  for(int k=0;k<4;k++){int nx=x+dx4[k],ny=y+dy4[k];
   if(nx<ax||nx>=ax+2||ny<ay||ny>=ay+2||seen[ny-ay][nx-ax]||game.furniture[ny][nx])continue;
   seen[ny-ay][nx-ax]=1;qx[tail]=nx;qy[tail++]=ny;
  }
 }
 if(tail!=empty)return 0;
 for(int y=ay;y<ay+2;y++)for(int x=ax;x<ax+2;x++)if(game.furniture[y][x]==1){
  int ok=0;for(int k=0;k<4;k++){int nx=x+dx4[k],ny=y+dy4[k];
   if(nx>=ax&&nx<ax+2&&ny>=ay&&ny<ay+2&&seen[ny-ay][nx-ax])ok=1;}
  if(!ok)return 0;
 }
 return 1;
}
/* tool: 0 remove, 1 service station, 2 plant, 3 bench, 4 lamp, 5 door.
   Rotation is clockwise: north, east, south, west. */
ActionResult game_layout_edit(int tool,int rot){
 int x=game.px,y=game.py,ax,ay,t=game_room_anchor(x,y,&ax,&ay);
 if(!game_layout_big(x,y)||tool<0||tool>5||rot<0||rot>3)return ACT_BLOCKED;
 for(int yy=ay;yy<ay+2;yy++)for(int xx=ax;xx<ax+2;xx++)if(game_patient_uses(xx,yy))return ACT_PATIENT_HERE;
 unsigned char f[2][2],r[2][2],d[2][2];
 for(int j=0;j<2;j++)for(int k=0;k<2;k++){f[j][k]=game.furniture[ay+j][ax+k];r[j][k]=game.rotation[ay+j][ax+k];d[j][k]=game.door[ay+j][ax+k];}
 if(tool==5){
  for(int j=0;j<2;j++)for(int k=0;k<2;k++)game.door[ay+j][ax+k]=0;
  game.door[y][x]=rot+1;
 }else{game.furniture[y][x]=tool;game.rotation[y][x]=rot;}
 if(!layout_valid(ax,ay)){
  for(int j=0;j<2;j++)for(int k=0;k<2;k++){game.furniture[ay+j][ax+k]=f[j][k];game.rotation[ay+j][ax+k]=r[j][k];game.door[ay+j][ax+k]=d[j][k];}
  return ACT_BLOCKED;
 }
 audio_play(SFX_BUILD);return ACT_OK;
}
ActionResult game_build(void){return game_build_size(1);}
ActionResult game_build_size(int size){
 int x=game.px,y=game.py,m=game.mode;
 if(m<0||m>6)return ACT_BLOCKED;
 if((m==1||m==2)&&game_room_count(1)<1)return ACT_NEED_CLINIC;
 if(m==2&&game_room_count(2)<1)return ACT_NEED_CLINIC;
 int n=(size==2&&(m==1||m==2))?2:1;
 /* Large clinical rooms unlock after the first hospital star. */
 if(n==2&&game_star_count()<1)return ACT_NEED_STAR;
 if(x+n>W||y+n>H)return ACT_BLOCKED;
 for(int yy=y;yy<y+n;yy++)for(int xx=x;xx<x+n;xx++){
  if(game.tile[yy][xx])return ACT_BLOCKED;
  /* Keep the exterior approach of every movable doorway clear. */
  for(int yy2=0;yy2<H;yy2++)for(int xx2=0;xx2<W;xx2++){
   int d=game.door[yy2][xx2];if(!d)continue;
   int nx=xx2+(d==2)-(d==4),ny=yy2+(d==3)-(d==1);
   if(nx==xx&&ny==yy)return ACT_BLOCKED;
  }
  if(game_patient_uses(xx,yy))return ACT_PATIENT_HERE;
 }
 /* Keep the entrance anchor reachable from at least one side. */
 if(n==2 && !(x>0&&floor_tile(x-1,y+1)))return ACT_BLOCKED;
 if(game.money<build_cost[m]*n*n)return ACT_NO_MONEY;
 int t=m<5?m+1:m+4;
 for(int yy=y;yy<y+n;yy++)for(int xx=x;xx<x+n;xx++)game.tile[yy][xx]=(xx==x&&yy==y)?t:t+5;
 if(n==2)layout_default(x,y);
 game.money-=build_cost[m]*n*n;audio_play(SFX_BUILD);return ACT_OK;
}
ActionResult game_sell(void){
 int x=game.px,y=game.py,t=game.tile[y][x],ax=x,ay=y;
 if(!t)return ACT_BLOCKED;
 int room=game_room_anchor(x,y,&ax,&ay);
 if(room)t=room;
 int n=(room>=1&&room<=3&&ax+1<W&&game.tile[ay][ax+1]==room+5)?2:1;
 for(int yy=ay;yy<ay+n;yy++)for(int xx=ax;xx<ax+n;xx++)if(game_patient_uses(xx,yy))return ACT_PATIENT_HERE;
 if(t==1&&game_room_count(1)==1&&(game_room_count(2)>0||game_room_count(3)>0))return ACT_NEED_CLINIC;
 int mode=t<=5?t-1:t-4;
 if(mode<0||mode>=7)return ACT_BLOCKED;
 for(int yy=ay;yy<ay+n;yy++)for(int xx=ax;xx<ax+n;xx++){game.tile[yy][xx]=0;game.broken[yy][xx]=0;game.furniture[yy][xx]=0;game.rotation[yy][xx]=0;game.door[yy][xx]=0;}
 game.money+=build_cost[mode]*n*n/2;audio_play(SFX_SELL);return ACT_OK;
}
int game_repair(void){
 int x=game.px,y=game.py,ax,ay;
 int type=game_room_anchor(x,y,&ax,&ay);
 if((type!=2&&type!=3)||!game.broken[ay][ax])return 0;
 if(game.money<100)return -1;
 game.money-=100;game.broken[ay][ax]=0;audio_play(SFX_REPAIR);return 1;
}
