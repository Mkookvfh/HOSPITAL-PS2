/* Shared drawing helpers. */
#ifndef GFX_H
#define GFX_H
#include <tamtypes.h>
#include <gsKit.h>
#include "profiler.h"
#define Z_OVERLAY 64000
#define Z_HUD 65000
static inline u64 col(int r,int g,int b){return GS_SETREG_RGBAQ(r,g,b,0x80,0);}
static inline void rect(GSGLOBAL *g,float x,float y,float w,float h,u64 c){profiler_draw_call_add(1);gsKit_prim_sprite(g,x,y,x+w,y+h,Z_HUD,c);}
/* UTF-8 labels use generated Noto Sans Thai bitmap glyphs. */
void label(GSGLOBAL *g,int x,int y,const char *s,int scale,int z,u64 c);
void number(GSGLOBAL *g,int x,int y,int n,int scale,u64 c);
#endif
