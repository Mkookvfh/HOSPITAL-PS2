#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "patient_queue.h"

Game game;
static int treating[MAX_PAT];
int game_patient_treating(int slot){return slot>=0&&slot<MAX_PAT?treating[slot]:0;}

int main(void){
 memset(&game,0,sizeof(game));memset(treating,0,sizeof(treating));
 Patient *current=&game.pat[1];
 current->active=1;current->stage=1;current->ticket=10;
 Patient *older=&game.pat[0];
 older->active=1;older->stage=1;older->ticket=5;
 assert(patient_has_older_waiter(current,2)==1);
 older->ticket=10;
 assert(patient_has_older_waiter(current,2)==0);
 older->ticket=0;
 assert(patient_has_older_waiter(current,2)==0);
 older->ticket=5;older->stage=2;
 assert(patient_has_older_waiter(current,2)==0);
 older->stage=1;treating[0]=1;
 assert(patient_has_older_waiter(current,2)==0);
 treating[0]=0;older->active=0;
 assert(patient_has_older_waiter(current,2)==0);
 puts("FIFO tests: PASS");
 return 0;
}
