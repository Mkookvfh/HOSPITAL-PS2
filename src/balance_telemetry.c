#include "game.h"
#include "staff.h"
#include "environment.h"
#include "balance_telemetry.h"
static BalanceTelemetry stats;
void balance_telemetry_reset(void){BalanceTelemetry zero={0};stats=zero;}
void balance_telemetry_tick(void){
 int active=game_active_patients(),clinic=game_queue_count(2),ward=game_queue_count(3);
 int fatigue=game_average_fatigue(0),nf=game_average_fatigue(1);
 if(active>stats.peakPatients)stats.peakPatients=active;
 if(clinic>stats.peakClinicQueue)stats.peakClinicQueue=clinic;
 if(ward>stats.peakWardQueue)stats.peakWardQueue=ward;
 if(nf>fatigue)fatigue=nf;
 if(fatigue>stats.peakFatigue)stats.peakFatigue=fatigue;
 if(game.money<100)stats.lowCashTicks++;
 if(game_ghost(0,0)>0)stats.ghostTicks++;
}
void balance_telemetry_arrival(void){stats.arrivals++;}
void balance_telemetry_cure(void){stats.cures++;}
void balance_telemetry_escape(void){stats.escapes++;}
void balance_telemetry_payroll_shortfall(void){stats.payrollShortfalls++;}
void balance_telemetry_research_complete(void){stats.researchCompletions++;}
void balance_telemetry_star(void){stats.starsEarned++;}
const BalanceTelemetry *balance_telemetry_get(void){return &stats;}
