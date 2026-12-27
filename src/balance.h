#ifndef BALANCE_H
#define BALANCE_H

/* Central tuning values for the existing simulation. Keep these integer-only
   and conservative for the PlayStation 2 target. */

/* Demand: reputation attracts patients, but room capacity must catch up. */
#define BALANCE_ARRIVAL_BASE 12
#define BALANCE_ARRIVAL_REPUTATION_SCALE 4
#define BALANCE_ARRIVAL_MIN_INTERVAL 5

/* Treatment reliability and reward scaling. */
#define BALANCE_FAILURE_BASE 5
#define BALANCE_FAILURE_FATIGUE_DIVISOR 22
#define BALANCE_FAILURE_SKILL_DIVISOR 25
#define BALANCE_FAILURE_CONFIDENCE_DIVISOR 16
#define BALANCE_FAILURE_ROOM_REDUCTION 2
#define BALANCE_FAILURE_SPECIALTY_REDUCTION 3
#define BALANCE_FAILURE_FORCED_BASE 8
#define BALANCE_FAILURE_FORCED_CONFIDENCE_DIVISOR 6
#define BALANCE_FAILURE_MAX 30
#define BALANCE_REWARD_SKILL_DIVISOR 6
#define BALANCE_REWARD_ROOM_BONUS 8
#define BALANCE_RESEARCH_BASE_POINTS 1
#define BALANCE_RESEARCH_DISEASE_DIVISOR 2
#define BALANCE_CLEANLINESS_QUALITY_DIVISOR 15

/* Staff progression and workload. */
#define BALANCE_DOCTOR_TRAINING_COST 225
#define BALANCE_NURSE_TRAINING_COST 180
#define BALANCE_TRAINING_BASE_SKILL 7
#define BALANCE_STAFF_HAPPINESS_SCORE_DIVISOR 20

/* Hospital comfort and environmental pressure. */
#define BALANCE_GHOST_CHANCE_PERCENT 12
#define BALANCE_GHOST_LIFETIME 60
#define BALANCE_GHOST_EFFECT_INTERVAL 18
#define BALANCE_DIRT_PATIENCE_THRESHOLD 50

/* Recurring funding is a baseline safety net, not a replacement for care income. */
#define BALANCE_FUNDING_BASE 65
#define BALANCE_FUNDING_REPUTATION_DIVISOR 2
#define BALANCE_FUNDING_PER_STAR 15

/* Pressure ramps with cures. Derived from saved data, so saves are unchanged. */
#define BALANCE_DIFFICULTY_CURES_PER_LEVEL 15
#define BALANCE_DIFFICULTY_MAX 3
#define BALANCE_EVENT_WAIT_MIN 110
#define BALANCE_EVENT_WAIT_SPREAD 111

#endif
