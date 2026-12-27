/* Core game state initialization and deterministic simulation orchestration. */
#include <string.h>
#include "game.h"
#include "patient.h"
#include "staff.h"
#include "events.h"
#include "economy.h"
#include "environment.h"
#include "balance_telemetry.h"

Game game;


void game_init(void){
 environment_init();memset(&game,0,sizeof(game));game.researchProject=-1;game_queue_reset();
 balance_telemetry_reset();game.px=5;game.py=5;game.money=1200;game.doctors=1;game.nurses=1;
 game.doctor_staff[0].active=1;game.doctor_staff[0].skill=50;game.doctor_staff[0].salary=80;game.doctor_staff[0].happiness=100;
 game.nurse_staff[0].active=1;game.nurse_staff[0].skill=50;game.nurse_staff[0].salary=60;game.nurse_staff[0].happiness=100;
 game.reputation=50;game.eventWait=180;game.eventSeed=0x51a7u;game.nextTicket=1;
}

void game_step(void){
 patient_feedback_tick();
 if(game.paused)return;
 if(++game.frame<(game.fast?6:12))return;
 game.frame=0;
 game.tick++;

 environment_ghost_tick();
 economy_research_tick();
 staff_begin_tick(game.doctor_staff,0);
 staff_begin_tick(game.nurse_staff,1);
 environment_dirt_tick();
 environment_janitor_step();
 economy_progression_tick();
 economy_payroll_tick();
 patient_arrivals_tick();
 events_tick();
 if(game.outage>0){balance_telemetry_tick();return;}
 patient_step();
 balance_telemetry_tick();
}
