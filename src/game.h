/* Game state and rules. No drawing or platform code here. */
#ifndef GAME_H
#define GAME_H
#define W 16
#define H 12
#define MAX_PAT 12
#define DISEASES 6
#define DIAG_RECEPTION 1
#define DIAG_CLINIC 2
#define DIAG_WARD 4

typedef enum {
 DISEASE_ROUTINE=0,
 DISEASE_MODERATE=1,
 DISEASE_COMPLEX=2,
 DISEASE_CRITICAL=3,
 DISEASE_BOUNCY=4,
 DISEASE_WARD_ONLY=5
} DiseaseType;
#define ROOM_TYPES 3
#define MAX_LEVEL 2
#define MAX_STAFF 8
#define MAX_JANITORS 4

typedef struct {
 int active,x,y,stage,wait,tx,ty,disease;
 int severity,patience,wealth,vip,ticket,queue;
 int satisfaction,mood,scene; /* 0 calm, 1 happy, 2 unhappy, 3 angry */
 int diagnosisConfidence,diagnosisSteps,diagnosisProgress,diagnosisForced;
} Patient;

typedef enum { STAFF_IDLE=0, STAFF_TREATING=1, STAFF_RESTING=2, STAFF_TRAINING=3 } StaffState;
typedef struct { int active,fatigue,state,skill,salary,happiness,training; } StaffMember;
#define SPECIALTIES 3
/* Doctor: general, diagnostics, complex cases. Nurse: general, care, critical care. */
typedef struct { int specialty,x,y,restingAtLounge; } StaffExtra;
typedef struct { int active,x,y,fatigue; } Janitor;

typedef struct {
 unsigned char tile[H][W];
 unsigned char broken[H][W];
 /* Interior layout: object 0=empty, 1=service, 2=plant, 3=bench, 4=lamp.
    Door is stored on its interior tile: 1=N, 2=E, 3=S, 4=W. */
 unsigned char furniture[H][W],rotation[H][W],door[H][W];
 Patient pat[MAX_PAT];
 int money,doctors,nurses,treated;
 StaffMember doctor_staff[MAX_STAFF],nurse_staff[MAX_STAFF];
 StaffExtra doctor_extra[MAX_STAFF],nurse_extra[MAX_STAFF];
 Janitor janitor[MAX_JANITORS]; unsigned char dirt[H][W]; int janitors;
 int research;
 int tech, researchTime, researchMask, researchProject; /* completed projects and remaining simulation ticks */
 int level[ROOM_TYPES];
 int seenTips; /* onboarding messages already shown */
 int px,py,mode;
 int spawn,fast,paused;
 int frame,tick;
 int reputation,angry;
 int emergencyTime, emergencyStart, emergencyResult; /* 0 inactive, 1 active, 2 won, 3 expired */
 int earnedStars; /* permanent hospital progression, 0..3 */
 int eventWait,outage,eventNotice,eventNoticeTime;
 unsigned int eventSeed,nextTicket;
} Game;

typedef enum {
 ACT_OK, ACT_NO_MONEY, ACT_NO_RESEARCH, ACT_MAX, ACT_PATIENT_HERE,
 ACT_NEED_CLINIC, ACT_BLOCKED, ACT_NO_PATIENT, ACT_NEED_STAR
} ActionResult;

extern Game game;
extern const int build_cost[7];
void game_init(void);
void game_step(void);
int game_active_patients(void);
int game_patient_spawn_interval(void);
int game_difficulty(void); /* 0..BALANCE_DIFFICULTY_MAX */
int game_patient_uses(int x,int y);
int game_queue_room(int slot); /* room tile index + 1, zero when not queued */
int game_patient_treating(int slot);
int game_patient_staff(int slot,int *nurse); /* staff index working on the patient, or -1 */
int game_patient_retry_ticks(int slot); /* transient treatment feedback */
int game_queue_count(int roomType); /* room type: clinic diagnosis=2, ward treatment=3 */
int game_patient_happiness(int slot); /* true only while assigned staff is treating this patient */
const char *game_disease_name(int disease);
int game_disease_room(int disease); /* treatment room tile type: ward=3 */
int game_disease_base_time(int disease);
int game_disease_reward(int disease);
int game_disease_contagious(int disease);
const char *game_disease_description(int disease);
const char *game_disease_symptom(int disease);
const char *game_disease_treatment(int disease);
const char *game_disease_announcement(int disease);
const char *game_patient_bark(int slot);
int game_disease_diagnostic_mask(int disease);
int game_disease_diagnosis_threshold(int disease);
int game_disease_diagnosis_steps(int disease);
int game_disease_cost(int disease);
int game_disease_severity(int disease);
int game_disease_patience_drain(int disease);
int game_disease_unlocked(int disease);
int game_average_skill(int nurse);
int game_average_happiness(int nurse);
int game_total_salary(void);
int game_period_funding(void);
int game_star_count(void);
int game_staff_limit(void);
void economy_progression_tick(void);
int game_emergency_progress(void);
int game_goal_progress(int goal);
int game_goal_target(int goal);
const char *game_goal_name(int goal);
ActionResult game_buy_research(void);
#define TECH_COUNT 12
int game_research_available(int project);
ActionResult game_start_project(int project);
const char *game_research_name(int tech);
const char *game_research_unlock(int tech);
int game_research_cost(int tech);
int game_research_duration(int tech);
int game_cleanliness(void);
int game_room_comfort(void);
int game_room_prestige(int x,int y);
int game_ghost(int *x,int *y);
int game_janitor_hire(void);
ActionResult game_staff_train(int nurse,int specialty);
const char *game_specialty_name(int nurse,int specialty);
const char *game_staff_action(int state);
void game_queue_reset(void);
ActionResult game_build(void);
ActionResult game_layout_edit(int tool,int rotation);
ActionResult game_layout_preview(int tool,int rotation);
void game_layout_defaults(void);
ActionResult game_build_size(int size);
/* Read-only placement check; cost is set even when placement is blocked. */
ActionResult game_build_preview(int size,int *cost);
ActionResult game_sell(void);
ActionResult game_hire(int nurse);
ActionResult game_fire(int nurse);
int game_average_fatigue(int nurse);
ActionResult game_upgrade(int room);
int game_upgrade_money(int room);
int game_upgrade_research(int room);
int game_repair(void);
ActionResult game_force_treatment(void); /* sends the oldest diagnosis patient to treatment */
#endif