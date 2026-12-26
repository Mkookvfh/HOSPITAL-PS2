#ifndef HOSPITAL_SIM_H
#define HOSPITAL_SIM_H
#include "game.h"
void sim_update(void);
int roomcount(int type);
int waiting_for_room(int x,int y);
int patient_uses(int x,int y);
int entrance_blocked(void);
int active_patients(void);
int reception_reachable(void);
#endif
