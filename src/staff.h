#ifndef STAFF_H
#define STAFF_H
#include "game.h"
void staff_queue_reset(void);
void staff_skill_up(StaffMember *staff,int index);
void staff_begin_tick(StaffMember *staff,int nurse);
int staff_idle_count(const StaffMember *staff);
void staff_release_patient(const Patient *p);
int staff_assign(StaffMember *staff,int nurse,Patient *p);
void staff_worked(StaffMember *staff,int index);
#endif
