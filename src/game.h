/* Game state and rules. No drawing or platform code here. */
#ifndef GAME_H
#define GAME_H

#define W 16
#define H 12
#define MAX_PAT 12
#define DISEASES 3
#define ROOM_TYPES 3 /* reception, clinic, ward; tile value 4 is plain floor */
#define MAX_LEVEL 2  /* shown to the player as LV1..LV3 */
#define MAX_STAFF 8

typedef struct { int active,x,y,stage,wait,tx,ty,disease; } Patient;

typedef struct {
 unsigned char tile[H][W];
 Patient pat[MAX_PAT];
 int money,doctors,nurses,treated;
 int research;            /* research points earned by curing */
 int level[ROOM_TYPES];   /* upgrade level per room type */
 int px,py,mode;          /* cursor and selected build type */
 int spawn,fast,paused;
 int frame,tick;
} Game;

typedef enum {
 ACT_OK, ACT_NO_MONEY, ACT_NO_RESEARCH, ACT_MAX, ACT_PATIENT_HERE,
 ACT_NEED_CLINIC, ACT_BLOCKED
} ActionResult;

extern Game game;
extern const int build_cost[4];

void game_init(void);
void game_step(void); /* call once per video frame */
int game_room_count(int type);
ActionResult game_build(void);
ActionResult game_sell(void);
ActionResult game_hire(int nurse);
ActionResult game_upgrade(int room); /* 0..ROOM_TYPES-1 */
int game_upgrade_money(int room);
int game_upgrade_research(int room);

#endif
