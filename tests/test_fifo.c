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
 /* A full station remains reserved even before its patient arrives. */
 memset(&game,0,sizeof(game));
 Patient *a=&game.pat[0],*w=&game.pat[1],*next=&game.pat[2];
 a->active=1;a->stage=1;a->ticket=1;a->x=1;a->y=1;
 a->tx=4;a->ty=3;a->queue=0;
 w->active=1;w->stage=1;w->ticket=2;w->queue=1;w->tx=3;w->ty=3;
 next->active=1;next->stage=1;next->ticket=3;next->queue=1;next->tx=2;next->ty=3;
 assert(patient_station_owner(4,3,w)==0);
 assert(patient_station_owner(4,3,a)==-1);
 assert(patient_station_owner(3,3,next)==-1);
 assert(patient_has_older_waiter(next,2));
 a->stage=2;a->ticket=4;a->queue=1;
 assert(patient_station_owner(4,3,w)==-1);
 assert(!patient_has_older_waiter(w,2));
 assert(patient_has_older_waiter(next,2));
 w->queue=0;w->tx=4;w->ty=3;
 assert(patient_station_owner(4,3,next)==1);
 w->active=0;
 assert(patient_station_owner(4,3,next)==-1);
 assert(patient_station_owner(-1,0,next)==-1);
 /* Saturate all stations, then release them one at a time. */
 memset(&game,0,sizeof(game));memset(treating,0,sizeof(treating));
 for(int i=0;i<MAX_PAT;i++){
  Patient *p=&game.pat[i];
  p->active=1;p->stage=1;p->ticket=i+1;p->queue=1;
  p->tx=1;p->ty=1;
 }
 assert(patient_has_older_waiter(&game.pat[MAX_PAT-1],2));
 game.pat[0].queue=0;game.pat[0].tx=4;game.pat[0].ty=3;
 treating[0]=1;
 game.pat[1].queue=0;game.pat[1].tx=5;game.pat[1].ty=4;
 treating[1]=1;
 assert(patient_station_owner(4,3,&game.pat[2])==0);
 assert(patient_station_owner(5,4,&game.pat[2])==1);
 assert(!patient_has_older_waiter(&game.pat[2],2));
 /* A completed patient no longer owns a station. */
 game.pat[0].stage=2;game.pat[0].queue=1; treating[0]=0;
 assert(patient_station_owner(4,3,&game.pat[2])==-1);
 assert(patient_station_owner(5,4,&game.pat[2])==1);
 /* An abandoned patient must not block the next ticket. */
 game.pat[2].active=0;
 assert(!patient_has_older_waiter(&game.pat[3],2));
 game.pat[1].active=0;
 assert(patient_station_owner(5,4,&game.pat[3])==-1);
 puts("FIFO and station reservation tests: PASS");
 return 0;
}
