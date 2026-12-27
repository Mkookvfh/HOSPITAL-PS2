/* Read-only map query and traversal API. */
#ifndef MAP_H
#define MAP_H
#include "game.h"
/* Grid direction order: east, west, south, north. */
int map_direction_x(int index);
int map_direction_y(int index);
int game_room_anchor(int x,int y,int *ax,int *ay);
int game_room_count(int type);
int game_layout_big(int x,int y);
int service_type(int x,int y);
int floor_tile(int x,int y);
int can_cross(int x,int y,int nx,int ny);
#endif
