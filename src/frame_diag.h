#ifndef FRAME_DIAG_H
#define FRAME_DIAG_H
#include <tamtypes.h>
#include <gsKit.h>
typedef enum{FRAME_DIAG_INPUT=0,FRAME_DIAG_PATHFINDING,FRAME_DIAG_AI,FRAME_DIAG_PHYSICS,FRAME_DIAG_RENDER_3D,FRAME_DIAG_RENDER_2D,FRAME_DIAG_AUDIO,FRAME_DIAG_IDLE,FRAME_DIAG_STAGE_COUNT}FrameDiagStage;
#define FRAME_DIAG_SIMULATION FRAME_DIAG_AI
#define FRAME_DIAG_WORLD FRAME_DIAG_RENDER_3D
#define FRAME_DIAG_EFFECTS FRAME_DIAG_RENDER_2D
#define FRAME_DIAG_UI FRAME_DIAG_RENDER_2D
#define FRAME_DIAG_GS_QUEUE FRAME_DIAG_IDLE
#define FRAME_DIAG_VSYNC FRAME_DIAG_IDLE
#ifndef FRAME_DIAG_ENABLED
#define FRAME_DIAG_ENABLED 1
#endif
#if FRAME_DIAG_ENABLED
void frame_diag_init(void);void frame_diag_input(u32);void frame_diag_begin_frame(void);void frame_diag_stage_begin(FrameDiagStage);void frame_diag_stage_end(FrameDiagStage);void frame_diag_draw(GSGLOBAL*);void frame_diag_end_frame(void);
#else
static inline void frame_diag_init(void){}static inline void frame_diag_input(u32 b){(void)b;}static inline void frame_diag_begin_frame(void){}static inline void frame_diag_stage_begin(FrameDiagStage s){(void)s;}static inline void frame_diag_stage_end(FrameDiagStage s){(void)s;}static inline void frame_diag_draw(GSGLOBAL*g){(void)g;}static inline void frame_diag_end_frame(void){}
#endif
#endif
