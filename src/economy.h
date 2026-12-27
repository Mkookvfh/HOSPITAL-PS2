#ifndef ECONOMY_H
#define ECONOMY_H
#include "game.h"
int clamp_reputation(int value);
void reputation_change(int amount);
void economy_research_tick(void);
void economy_payroll_tick(void);
#endif
