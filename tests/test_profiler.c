#include "profiler.h"
#include <assert.h>
#include <stdio.h>
int main(void){unsigned int i;profiler_reset();for(i=1;i<=60;i++)profiler_sample(PROFILER_AI,i*100);assert(profiler_average_us(PROFILER_AI)==3050);profiler_sample(PROFILER_AI,13000);assert(profiler_latest_us(PROFILER_AI)==13000);assert(profiler_over_budget(PROFILER_AI));profiler_draw_call_add(75);profiler_draw_call_add(30);assert(profiler_draw_calls()==105);assert(profiler_draw_calls_peak()==105);puts("PROFILER PASS");return 0;}
