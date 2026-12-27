/* Map queries and path traversal; construction mutations remain separate. */
#include "game.h"
#include "map.h"

static const int direction_x[4]={1,-1,0,0};
static const int direction_y[4]={0,0,1,-1};
int map_direction_x(int index){return index>=0&&index<4?direction_x[index]:0;}
int map_direction_y(int index){return index>=0&&index<4?direction_y[index]:0;}

int game_room_anchor(int x,int y,int *ax,int *ay){
 if(x<0||x>=W||y<0||y>=H)return 0;
 int t=game.tile[y][x];
 if(t>=1&&t<=4){if(ax)*ax=x;if(ay)*ay=y;return t;}
 if(t<6||t>8)return 0;
 int base=t-5;
 for(int dy=0;dy<=1;dy++)for(int dx=0;dx<=1;dx++){
  int a=x-dx,b=y-dy;
  if(a<0||b<0||a+1>=W||b+1>=H)continue;
  if(game.tile[b][a]==base&&game.tile[b][a+1]==t&&game.tile[b+1][a]==t&&game.tile[b+1][a+1]==t){
   if(ax)*ax=a;
   if(ay)*ay=b;
   return base;
  }
 }
 return 0;
}

int game_room_count(int type){
 int n=0;for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(game.tile[y][x]==type)n++;
 return n;
}

int game_layout_big(int x,int y){
 int ax,ay,t=game_room_anchor(x,y,&ax,&ay);
 return (t==2||t==3)&&ax+1<W&&game.tile[ay][ax+1]==t+5;
}
int service_type(int x,int y){
 int ax,ay,t=game_room_anchor(x,y,&ax,&ay);
 if(!t)return 0;
 if(game_layout_big(x,y))return game.furniture[y][x]==1?t:0;
 return x==ax&&y==ay?t:0;
}
int floor_tile(int x,int y){
 if(x<0||x>=W||y<0||y>=H)return 0;
 int t=game.tile[y][x];
 return t==0||t==4||(game_layout_big(x,y)&&game.furniture[y][x]==0);
}
int can_cross(int x,int y,int nx,int ny){
 if(x<0||x>=W||y<0||y>=H||nx<0||nx>=W||ny<0||ny>=H)return 0;
 /* Traversal is one cardinal tile at a time; never bypass a doorway. */
 int dx=nx-x,dy=ny-y;
 if(!((dx==0&&(dy==1||dy==-1))||(dy==0&&(dx==1||dx==-1))))return 0;
 int ax=0,ay=0,bx=0,by=0;
 game_room_anchor(x,y,&ax,&ay);game_room_anchor(nx,ny,&bx,&by);
 int bigA=game_layout_big(x,y),bigB=game_layout_big(nx,ny);
 if(bigA&&bigB&&ax==bx&&ay==by)return 1;
 int dir=nx>x?2:nx<x?4:ny>y?3:1;
 if(bigA&&game.door[y][x]!=dir)return 0;
 if(bigB&&game.door[ny][nx]!=((dir+1)%4+1))return 0;
 return 1;
}

