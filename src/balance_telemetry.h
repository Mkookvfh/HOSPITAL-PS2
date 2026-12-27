#ifndef BALANCE_TELEMETRY_H
#define BALANCE_TELEMETRY_H
typedef struct {
 int arrivals,cures,escapes,peakPatients,peakClinicQueue,peakWardQueue,peakFatigue;
 int payrollShortfalls,lowCashTicks,ghostTicks,researchCompletions,starsEarned;
} BalanceTelemetry;
void balance_telemetry_reset(void);
void balance_telemetry_tick(void);
void balance_telemetry_arrival(void);
void balance_telemetry_cure(void);
void balance_telemetry_escape(void);
void balance_telemetry_payroll_shortfall(void);
void balance_telemetry_research_complete(void);
void balance_telemetry_star(void);
const BalanceTelemetry *balance_telemetry_get(void);
#endif
