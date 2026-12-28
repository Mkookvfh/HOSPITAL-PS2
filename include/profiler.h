#ifndef PROFILER_H
#define PROFILER_H
#define PROFILER_SLOT_COUNT 8
#define PROFILER_HISTORY 60
#define PROFILER_WARN_US 12000u
typedef enum { PROFILER_INPUT=0,PROFILER_PATHFINDING,PROFILER_AI,PROFILER_PHYSICS,PROFILER_RENDER_3D,PROFILER_RENDER_2D,PROFILER_AUDIO,PROFILER_IDLE } ProfilerSlot;
void profiler_reset(void);
void profiler_sample(ProfilerSlot slot,unsigned int elapsed_us);
unsigned int profiler_average_us(ProfilerSlot slot);
unsigned int profiler_latest_us(ProfilerSlot slot);
int profiler_over_budget(ProfilerSlot slot);
void profiler_draw_call_add(unsigned int count);
unsigned int profiler_draw_calls(void);
unsigned int profiler_draw_calls_peak(void);
void profiler_draw_calls_reset(void);
#endif
