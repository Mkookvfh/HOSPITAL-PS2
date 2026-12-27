#include <assert.h>
#include <stdio.h>
#include "game.h"
#include "balance_telemetry.h"
Game game;
static int activePatients,clinicQueue,wardQueue,doctorFatigue,nurseFatigue,ghostLife;
int game_active_patients(void){return activePatients;}
int game_queue_count(int room){return room==2?clinicQueue:room==3?wardQueue:0;}
int game_average_fatigue(int nurse){return nurse?nurseFatigue:doctorFatigue;}
int game_ghost(int *x,int *y){if(x)*x=0;if(y)*y=0;return ghostLife;}
int main(void){
 const BalanceTelemetry *t;
 balance_telemetry_reset();t=balance_telemetry_get();
 assert(t->arrivals==0&&t->cures==0&&t->escapes==0);
 balance_telemetry_arrival();balance_telemetry_arrival();balance_telemetry_cure();balance_telemetry_escape();
 balance_telemetry_payroll_shortfall();balance_telemetry_research_complete();balance_telemetry_star();
 t=balance_telemetry_get();
 assert(t->arrivals==2&&t->cures==1&&t->escapes==1);
 assert(t->payrollShortfalls==1&&t->researchCompletions==1&&t->starsEarned==1);
 activePatients=8;clinicQueue=4;wardQueue=3;doctorFatigue=82;nurseFatigue=65;game.money=50;ghostLife=20;
 balance_telemetry_tick();t=balance_telemetry_get();
 assert(t->peakPatients==8&&t->peakClinicQueue==4&&t->peakWardQueue==3);
 assert(t->peakFatigue==82&&t->lowCashTicks==1&&t->ghostTicks==1);
 activePatients=2;clinicQueue=1;wardQueue=0;doctorFatigue=30;nurseFatigue=35;game.money=500;ghostLife=0;
 balance_telemetry_tick();t=balance_telemetry_get();
 assert(t->peakPatients==8&&t->peakClinicQueue==4&&t->peakWardQueue==3&&t->peakFatigue==82);
 assert(t->lowCashTicks==1&&t->ghostTicks==1);
 balance_telemetry_reset();t=balance_telemetry_get();
 assert(t->arrivals==0&&t->payrollShortfalls==0&&t->peakPatients==0);
 puts("Balance telemetry counters and peak sampling: PASS");return 0;
}
