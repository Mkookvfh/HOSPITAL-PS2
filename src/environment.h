#ifndef ENVIRONMENT_H
#define ENVIRONMENT_H
#include "game.h"
void environment_init(void);
void environment_ghost_tick(void);
void environment_dirt_tick(void);
void environment_janitor_step(void);
void ghost_from_angry_patient(const Patient *p);
int game_ghost(int *x,int *y);
int game_room_comfort(void);
int game_room_prestige(int x,int y);
int game_cleanliness(void);
#endif
