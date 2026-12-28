/* 3D world renderer and camera. Reads the game state, never changes it. */
#ifndef RENDER3D_H
#define RENDER3D_H
#include <gsKit.h>
#include "game.h"

#define ZOOM_LEVELS 4

typedef struct { float x,y; int z; } Point;

extern int camzoom; /* 0..ZOOM_LEVELS-1; zoomed views follow the cursor */

void camera_update(void);
void camera_rotate(int direction);
int camera_cursor_turn(void); /* Cardinal D-pad mapping with yaw hysteresis */
void camera_cursor_moved(void);
void camera_zoom(void);
void camera_pan(int screen_dx,int screen_dy); /* one-frame screen-space pan input */
Point project(float x,float y,float h); /* world tile units to screen */
int on_screen(Point p);
void patient_visual_update(void); /* once per frame; smooths tile movement */
int patient_walk_phase(int slot);
void patient_pos(int slot,float *x,float *y);
void world_draw(GSGLOBAL *g);

/* Shared low-poly box primitive for modular room assets. */
void render3d_box(GSGLOBAL *g,float x0,float y0,float x1,float y1,float h0,float h1,int r,int green,int b);

#endif
