#include "game.h"
#include "patient_queue.h"

int patient_has_older_waiter(const Patient *p,int roomType){
 (void)roomType;
 for(int i=0;i<MAX_PAT;i++){
  const Patient *q=&game.pat[i];
  if(q==p||!q->active||q->stage!=p->stage||q->ticket<=0||
     q->ticket>=p->ticket||game_patient_treating(i))continue;
  return 1;
 }
 return 0;
}
