#include "profiler.h"
#if !defined(PROFILER_ENABLED) || PROFILER_ENABLED
#include <string.h>

static unsigned int history[PROFILER_SLOT_COUNT][PROFILER_HISTORY],sum[PROFILER_SLOT_COUNT],latest[PROFILER_SLOT_COUNT],cursor[PROFILER_SLOT_COUNT],count[PROFILER_SLOT_COUNT];
static unsigned int draws,draw_peak;
void profiler_reset(void){memset(history,0,sizeof(history));memset(sum,0,sizeof(sum));memset(latest,0,sizeof(latest));memset(cursor,0,sizeof(cursor));memset(count,0,sizeof(count));draws=draw_peak=0;}
void profiler_sample(ProfilerSlot s,unsigned int us){unsigned int i;if((unsigned int)s>=PROFILER_SLOT_COUNT)return;i=cursor[s];if(count[s]==PROFILER_HISTORY)sum[s]-=history[s][i];else count[s]++;history[s][i]=us;sum[s]+=us;latest[s]=us;cursor[s]=(i+1)%PROFILER_HISTORY;}
unsigned int profiler_average_us(ProfilerSlot s){return (unsigned int)s<PROFILER_SLOT_COUNT&&count[s]?sum[s]/count[s]:0;}
unsigned int profiler_latest_us(ProfilerSlot s){return (unsigned int)s<PROFILER_SLOT_COUNT?latest[s]:0;}
int profiler_over_budget(ProfilerSlot s){return profiler_latest_us(s)>PROFILER_WARN_US;}
void profiler_draw_call_add(unsigned int n){draws+=n;if(draws>draw_peak)draw_peak=draws;}
unsigned int profiler_draw_calls(void){return draws;}
unsigned int profiler_draw_calls_peak(void){return draw_peak;}
void profiler_draw_calls_reset(void){draws=0;}

#else
void profiler_reset(void){}
void profiler_sample(ProfilerSlot s,unsigned int u){(void)s;(void)u;}
unsigned int profiler_average_us(ProfilerSlot s){(void)s;return 0;}
unsigned int profiler_latest_us(ProfilerSlot s){(void)s;return 0;}
int profiler_over_budget(ProfilerSlot s){(void)s;return 0;}
void profiler_draw_call_add(unsigned int n){(void)n;}
unsigned int profiler_draw_calls(void){return 0;}
unsigned int profiler_draw_calls_peak(void){return 0;}
void profiler_draw_calls_reset(void){}
#endif
