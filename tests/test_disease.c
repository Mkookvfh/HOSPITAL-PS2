#include <assert.h>
#include <string.h>
#include "game.h"
Game game;
int game_room_count(int type) { return type >= 1 && type <= 3 ? 1 : 0; }
int main(void) {
 for(int i=0;i<DISEASES;i++){
  assert(strlen(game_disease_name(i))>0);
  assert(strlen(game_disease_description(i))>0);
  assert(strlen(game_disease_announcement(i))>0);
  assert(game_disease_room(i)==3);
  assert(game_disease_base_time(i)>0);
  assert(game_disease_cost(i)>0);
  assert(game_disease_diagnosis_threshold(i)>0 && game_disease_diagnosis_threshold(i)<=100);
  assert(game_disease_diagnosis_steps(i)>0);
 }
 assert(!game_disease_unlocked(-1));
 assert(!game_disease_unlocked(DISEASES));
 assert(game_disease_unlocked(DISEASE_ROUTINE));
 assert(!game_disease_unlocked(DISEASE_CRITICAL));
 game.researchMask=511;game.reputation=100;
 game.level[0]=2;game.level[1]=2;game.level[2]=2;
 for(int i=0;i<DISEASES;i++) assert(game_disease_unlocked(i));
 return 0;
}
