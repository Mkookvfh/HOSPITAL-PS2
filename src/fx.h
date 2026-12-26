/* Small screen effects: money popups and vapour above sick patients. */
#ifndef FX_H
#define FX_H
#include <gsKit.h>

void fx_reset(void);
void fx_money(float x,float y,int amount); /* world tile units */
void fx_cure(float x,float y,int disease); /* small bounded burst on successful treatment */
void fx_update(void); /* once per unpaused frame */
void fx_draw(GSGLOBAL *g);

#endif
