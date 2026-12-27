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

int patient_station_owner(int x,int y,const Patient *exclude){
 if(x<0||x>=W||y<0||y>=H)return -1;
 for(int i=0;i<MAX_PAT;i++){
  const Patient *p=&game.pat[i];
  if(p!=exclude&&p->active&&p->stage>=0&&p->stage<3&&!p->queue&&
     p->tx==x&&p->ty==y)return i;
 }
 return -1;
}
