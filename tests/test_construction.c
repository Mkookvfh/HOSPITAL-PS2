#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "map.h"

Game game;

int game_patient_uses(int x,int y){(void)x;(void)y;return 0;}
int game_star_count(void){return 1;}
void audio_play(int sound){(void)sound;}

int main(void){
 memset(&game,0,sizeof(game));
 /* A valid 2x2 clinic: two service desks, one connected free tile and one door. */
 game.tile[2][2]=2;game.tile[2][3]=7;
 game.tile[3][2]=7;game.tile[3][3]=7;
 game.furniture[2][2]=1;
 game.furniture[3][3]=1;
 game.door[3][2]=4;
 game.px=2;game.py=2;
 assert(game_layout_edit(0,0)==ACT_OK);
 assert(game.furniture[2][2]==0);
 /* Removing the final service station must be rejected and rolled back. */
 game.px=3;game.py=3;
 assert(game_layout_edit(0,0)==ACT_BLOCKED);
 assert(game.furniture[3][3]==1);
 puts("room validation tests: PASS");
 return 0;
}
