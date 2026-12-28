/* Follow-camera selection of one patient or staff member, plus where the
   renderer places working staff. Reads game state, never changes it. */
#ifndef FOCUS_H
#define FOCUS_H
#include <tamtypes.h>
#include <gsKit.h>

int focus_active(void);
int focus_input(u32 held,u32 hit); /* 1 when the input was consumed */
int focus_position(float *x,float *y); /* 0 when not following anyone */
void focus_marker(GSGLOBAL *g);
void focus_panel(GSGLOBAL *g);
void focus_reset(void);

/* Bedside position of the staff member working on patient slot. */
void staff_work_pos(int slot,float *x,float *y,int *stride);

#endif
