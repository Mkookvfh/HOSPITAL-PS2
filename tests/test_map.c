#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "map.h"

Game game;

static void reset_map(void){memset(&game,0,sizeof(game));}

int main(void){
 int ax=-1,ay=-1;
 reset_map();
 game.tile[2][3]=2;
 assert(game_room_anchor(3,2,&ax,&ay)==2 && ax==3 && ay==2);
 assert(game_room_count(2)==1);
 assert(game_room_anchor(-1,2,0,0)==0);
 assert(game_room_anchor(W,2,0,0)==0);
 assert(floor_tile(0,0)==1);
 assert(floor_tile(-1,0)==0 && floor_tile(W,0)==0);

 reset_map();
 game.tile[2][2]=2; game.tile[2][3]=7;
 game.tile[3][2]=7; game.tile[3][3]=7;
 assert(game_room_anchor(3,3,&ax,&ay)==2 && ax==2 && ay==2);
 assert(game_layout_big(2,2)==1 && game_layout_big(3,3)==1);
 assert(game_room_count(2)==1);
 game.furniture[2][2]=1;
 assert(service_type(2,2)==2);
 assert(service_type(3,2)==0);
 game.furniture[2][2]=0;
 assert(floor_tile(2,2)==1);
 game.furniture[2][2]=2;
 assert(floor_tile(2,2)==0);
 game.furniture[2][2]=0;

 /* Direction order: east, west, south, north; doors: N=1,E=2,S=3,W=4. */
 assert(map_direction_x(0)==1 && map_direction_y(0)==0);
 assert(map_direction_x(1)==-1 && map_direction_y(1)==0);
 assert(map_direction_x(2)==0 && map_direction_y(2)==1);
 assert(map_direction_x(3)==0 && map_direction_y(3)==-1);
 assert(map_direction_x(-1)==0 && map_direction_y(4)==0);
 game.door[3][2]=4;
 assert(can_cross(1,3,2,3)==1);
 assert(can_cross(3,3,2,3)==1);
 assert(can_cross(-1,3,2,3)==0);
 assert(can_cross(2,3,W,3)==0);

 reset_map();
 game.tile[0][0]=1; game.tile[0][1]=2; game.tile[0][2]=3; game.tile[0][3]=4;
 assert(game_room_count(1)==1 && game_room_count(2)==1);
 assert(game_room_count(3)==1 && game_room_count(4)==1);
 puts("map tests: PASS");
 return 0;
}
