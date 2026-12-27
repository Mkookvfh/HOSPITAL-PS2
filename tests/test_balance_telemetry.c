#include <assert.h>
#include <stdio.h>
#include "balance_telemetry.h"
int main(void){
 const BalanceTelemetry *t;
 balance_telemetry_reset();t=balance_telemetry_get();
 assert(t->arrivals==0&&t->cures==0&&t->escapes==0);
 balance_telemetry_arrival();balance_telemetry_arrival();balance_telemetry_cure();balance_telemetry_escape();
 balance_telemetry_payroll_shortfall();balance_telemetry_research_complete();balance_telemetry_star();
 t=balance_telemetry_get();
 assert(t->arrivals==2&&t->cures==1&&t->escapes==1);
 assert(t->payrollShortfalls==1&&t->researchCompletions==1&&t->starsEarned==1);
 balance_telemetry_reset();t=balance_telemetry_get();
 assert(t->arrivals==0&&t->payrollShortfalls==0);
 puts("Balance telemetry counters: PASS");return 0;
}
