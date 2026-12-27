#ifndef PATIENT_H
#define PATIENT_H
#include "game.h"
extern const int dx[4],dy[4];
int service_type(int x,int y);
int floor_tile(int x,int y);
int can_cross(int x,int y,int nx,int ny);
void ghost_from_angry_patient(const Patient *p);
int patient_slot(const Patient *p);
int ticket_next(void);
void patient_mood(Patient *p);
void spawn_patient(int vip,int eventSpawn);
void patient_feedback_tick(void);
void patient_arrivals_tick(void);
void patient_step(void);
#endif
