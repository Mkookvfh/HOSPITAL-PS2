#ifndef PATIENT_H
#define PATIENT_H
#include "map.h"
int patient_slot(const Patient *p);
int ticket_next(void);
void patient_mood(Patient *p);
void spawn_patient(int vip,int eventSpawn);
void patient_feedback_tick(void);
void patient_arrivals_tick(void);
void patient_step(void);
#endif
