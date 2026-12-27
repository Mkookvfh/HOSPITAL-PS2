/* Lightweight PS2 frame-stage profiler. */
#ifndef FRAME_DIAG_H
#define FRAME_DIAG_H

#include <tamtypes.h>
#include <gsKit.h>

typedef enum {
    FRAME_DIAG_SIMULATION = 0,
    FRAME_DIAG_WORLD,
    FRAME_DIAG_EFFECTS,
    FRAME_DIAG_UI,
    FRAME_DIAG_GS_QUEUE,
    FRAME_DIAG_VSYNC,
    FRAME_DIAG_STAGE_COUNT
} FrameDiagStage;

#ifndef FRAME_DIAG_ENABLED
#define FRAME_DIAG_ENABLED 1
#endif

#if FRAME_DIAG_ENABLED
void frame_diag_init(void);
void frame_diag_input(u32 buttons);
void frame_diag_begin_frame(void);
void frame_diag_stage_begin(FrameDiagStage stage);
void frame_diag_stage_end(FrameDiagStage stage);
void frame_diag_draw(GSGLOBAL *g);
void frame_diag_end_frame(void);
#else
/* Compile-time no-ops: no timer reads, state, or overlay in release builds. */
static inline void frame_diag_init(void) {}
static inline void frame_diag_input(u32 buttons) { (void)buttons; }
static inline void frame_diag_begin_frame(void) {}
static inline void frame_diag_stage_begin(FrameDiagStage stage) { (void)stage; }
static inline void frame_diag_stage_end(FrameDiagStage stage) { (void)stage; }
static inline void frame_diag_draw(GSGLOBAL *g) { (void)g; }
static inline void frame_diag_end_frame(void) {}
#endif

#endif
