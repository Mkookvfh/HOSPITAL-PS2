#include "sim.h"
#include "audio.h"
#include <stdlib.h>
static int findroom(int type,int x,int y,int *ox,int *oy){
 int best=999;
 for(int j=0;j<H;j++)for(int i=0;i<W;i++)if(tile[j][i]==type){
  int d=abs(i-x)+abs(j-y);if(d<best){best=d;*ox=i;*oy=j;}
 }return best!=999;
}
int roomcount(int type){int n=0;for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(tile[y][x]==type)n++;return n;}
int patient_uses(int x,int y){
 for(int i=0;i<MAX_PAT;i++)if(pat[i].active &&
  ((pat[i].x==x && pat[i].y==y)||(pat[i].tx==x && pat[i].ty==y)))return 1;
 return 0;
}
/* Queue targets are transient; rebuilt each simulation tick. */
static int queueRoom[MAX_PAT];
int waiting_for_room(int x,int y){
 int n=0;for(int i=0;i<MAX_PAT;i++)if(pat[i].active && queueRoom[i]==y*W+x+1)n++;
 return n;
}
static int occupied(int x,int y,const Patient *self){
 for(int i=0;i<MAX_PAT;i++)if(pat[i].active && &pat[i]!=self && pat[i].x==x && pat[i].y==y)return 1;
 return 0;
}
static int floor_tile(int x,int y){return tile[y][x]==0 || tile[y][x]==4;}
/* BFS over corridors only. Rooms are terminal destinations, never shortcuts.
   Select a free room, or a reachable free corridor tile near a busy room. */
static int route(Patient *p,int type,int move,int staffAvailable){
 int q[W*H],first[W*H],dist[W*H],head=0,tail=0;
 int start=p->y*W+p->x;
 for(int i=0;i<W*H;i++){first[i]=-1;dist[i]=-1;}
 first[start]=start;dist[start]=0;q[tail++]=start;
 const int dx[4]={1,-1,0,0},dy[4]={0,0,1,-1};
 int best=-1,score=99999,room=-1,serving=0;
 while(head<tail){
  int v=q[head++],x=v%W,y=v/W;
  for(int k=0;k<4;k++){
   int nx=x+dx[k],ny=y+dy[k];
   if(nx<0||nx>=W||ny<0||ny>=H)continue;
   int n=ny*W+nx;
   if(tile[ny][nx]==type && !broken[ny][nx]){
    int freeRoom=!occupied(nx,ny,p) && staffAvailable;
    int candidate=freeRoom?n:v;
    int cost=(freeRoom?0:10000)+dist[v]*10;
    if(cost<score){score=cost;best=candidate;room=n;serving=freeRoom;}
   }
   if(first[n]>=0 || !floor_tile(nx,ny) || occupied(nx,ny,p))continue;
   first[n]=v==start?n:first[v];dist[n]=dist[v]+1;q[tail++]=n;
  }
  /* A patient already inside its destination stays there. */
  if(v==start && tile[y][x]==type && !broken[y][x] && (staffAvailable || p->wait>0)){
   best=start;room=start;serving=1;break;
  }
 }
 if(best<0)return 0;
 if(move){
  int idx=(int)(p-pat);
  if(idx>=0 && idx<MAX_PAT && !serving)queueRoom[idx]=room+1;
  p->tx=best%W;p->ty=best/W;
  if(best!=start){int step=first[best];p->x=step%W;p->y=step/W;}
 }else{p->tx=best%W;p->ty=best/W;}
 return 1;
}
int entrance_blocked(void){
 return tile[H-1][0]!=0 && tile[H-1][0]!=4;
}
int active_patients(void){
 int n=0;for(int i=0;i<MAX_PAT;i++)if(pat[i].active)n++;return n;
}
int reception_reachable(void){
 Patient p={0};p.x=0;p.y=H-1;
 return !entrance_blocked() && route(&p,1,0,1);
}
/* 0 Routine, 1 Moderate, 2 Complex, 3 Critical. */
static int patience_limit(int disease,int severity){
 return 100-disease*10-severity*5;
}
static void wait_patient(Patient *p){
 if(p->patience>0) --p->patience;
 if(p->patience<=0){
  p->active=0;angry++;audio_event(AUDIO_LEAVE);
  reputation-=3;if(reputation<0)reputation=0;
 }
}
/* FIFO tickets are assigned on entering each stage. */
static int next_ticket(void){
 int max=0;for(int i=0;i<MAX_PAT;i++)if(pat[i].active && pat[i].ticket>max)max=pat[i].ticket;
 return max+1;
}
static int ahead_waiting(const Patient *p){
 for(int i=0;i<MAX_PAT;i++){
  const Patient *q=&pat[i];
  if(q!=p && q->active && q->stage==p->stage && q->ticket>0 &&
     q->ticket<p->ticket && q->wait==0)return 1;
 }
 return 0;
}
static unsigned int roll_event(void){eventSeed=eventSeed*1664525u+1013904223u;return eventSeed>>8;}
static void events(void){
 if(eventNoticeTime>0 && --eventNoticeTime==0){
  if(eventNotice==2)eventmsg(7);
  else if(eventNotice==5)eventmsg(10);
 }
 if(outage>0){if(--outage==0)eventmsg(6);return;}
 if(eventWait>0 && --eventWait>0)return;
 eventWait=150+(int)(roll_event()%151u);
 int e=(int)(roll_event()%5u);
 if(e==0){outage=40+(int)(roll_event()%21u);eventmsg(1);}
 else if(e==1 || e==2){
  int count=e==1?3+(int)(roll_event()%3u):1,added=0;
  for(int i=0;i<MAX_PAT && added<count;i++)if(!pat[i].active){
   Patient p={0};p.x=0;p.y=H-1;
   if(entrance_blocked()||occupied(0,H-1,NULL)||!route(&p,1,0,1))break;
   p.active=1;p.disease=(int)(roll_event()%3u);p.severity=1+(int)(roll_event()%5u);
   p.vip=e==2;p.wealth=p.vip;p.patience=patience_limit(p.disease,p.severity);p.ticket=next_ticket();pat[i]=p;added++;
  }
  if(added){eventmsg(e==1?2:3);audio_event(AUDIO_ARRIVE);}
 }else if(e==3){
  int xs[W*H],ys[W*H],n=0;
  for(int y=0;y<H;y++)for(int x=0;x<W;x++)if((tile[y][x]==2||tile[y][x]==3)&&!broken[y][x]){xs[n]=x;ys[n++]=y;}
  if(n){int k=(int)(roll_event()%(unsigned)n);broken[ys[k]][xs[k]]=1;eventmsg(4);}
 }else{reputation+=3;if(reputation>100)reputation=100;eventmsg(5);}
}
static unsigned int staffRoll=12345u;
static int worker(unsigned char *fat,int count,int *busy){
 int best=-1;
 for(int i=0;i<count;i++)if(!busy[i] && (best<0 || fat[i]<fat[best]))best=i;
 if(best>=0)busy[best]=1;
 return best;
}
void sim_update(void){
 if(paused)return;
 if(++frame<(fast?6:12))return;
 frame=0;
 tick++;
 if(researchId>=0 && researchLeft>0 && --researchLeft==0){levels[researchId]++;researchId=-1;msg(14);}
 events();
 if(outage>0)return;
 int interval=5-reputation/25-levels[2];if(interval<1)interval=1; /* 5 ticks at 0, 1 at 100 */
 if(++spawn>=interval){
  spawn=0;
  for(int i=0;i<MAX_PAT;i++)if(!pat[i].active){
   Patient p={0};p.x=0;p.y=H-1;
   if(!entrance_blocked() && !occupied(0,H-1,NULL) && route(&p,1,0,1)){
    p.active=1;
    unsigned roll=(unsigned)tick*1103515245u+(unsigned)(i+1)*12345u;
    roll^=roll>>16;roll*=2246822519u;roll^=roll>>13;
    int complexChance=5+reputation*35/100;
    int n=(int)(roll%100u);
    p.disease=n<complexChance/4?3:n<complexChance?2:n<complexChance+25?1:0;
    p.severity=1+(int)((roll>>8)%5u);
    p.wealth=((roll>>16)%100u < (unsigned)(10+reputation*40/100));
    p.patience=patience_limit(p.disease,p.severity);
    p.ticket=next_ticket();pat[i]=p;audio_event(AUDIO_ARRIVE);
   }
   break;
  }
 }
 int db[8]={0},nb[8]={0};
 for(int i=0;i<MAX_PAT;i++)queueRoom[i]=0;
 /* Process oldest first, independent of reusable patient array slots. */
 int order[MAX_PAT],count=0;
 for(int i=0;i<MAX_PAT;i++)if(pat[i].active){
  if(pat[i].ticket<=0)pat[i].ticket=next_ticket();
  int j=count;while(j>0 && pat[order[j-1]].ticket>pat[i].ticket){order[j]=order[j-1];j--;}
  order[j]=i;count++;
 }
 for(int k=0;k<count;k++){
  int i=order[k];Patient *p=&pat[i];if(!p->active)continue;
  if(p->stage==3){p->active=0;audio_event(AUDIO_LEAVE);continue;}
  int needed=p->stage+1;
  int ox=p->x,oy=p->y;
  int available=1;
  if(p->stage==1){available=0;for(int j=0;j<doctors;j++)if(!db[j])available=1;}
  if(p->stage==2){available=0;for(int j=0;j<nurses;j++)if(!nb[j])available=1;}
  if(p->wait==0 && ahead_waiting(p))available=0;
  if(!route(p,needed,1,available)){p->wait=0;wait_patient(p);continue;}
  if(p->x!=p->tx || p->y!=p->ty){p->wait=0;wait_patient(p);continue;}
  if(queueRoom[i]){p->wait=0;wait_patient(p);continue;}
  if(ox!=p->x || oy!=p->y){
   if(levels[0] && (tick%4)<levels[0] && (p->x!=p->tx||p->y!=p->ty))route(p,needed,1,available);
   p->wait=0;continue;
  }
  int disease=p->disease,severity=p->severity;
  if((p->stage==1 && doctors<=0)||(p->stage==2 && nurses<=0)){
   wait_patient(p);continue;
  }
  int w=-1;unsigned char *fat=NULL;
  if(p->stage==1){w=worker(docFat,doctors,db);fat=docFat;}
  if(p->stage==2){w=worker(nurseFat,nurses,nb);fat=nurseFat;}
  if(fat && w<0){wait_patient(p);continue;}
  if(fat && w>=0){
   int v=fat[w];if(v<100)fat[w]++;
   staffRoll=staffRoll*1664525u+1013904223u;
   if(v>=60 && (int)((staffRoll>>16)%100u)<(v-50)/2){
    p->wait=0;reputation-=2;if(reputation<0)reputation=0;continue;
   }
  }
  if(p->stage==0){p->stage=1;p->wait=0;p->ticket=next_ticket();}
  else if(p->stage==1 && doctors>0){
   int duration=4+disease*2+(severity-1)+(w>=0?docFat[w]/20:0);
   duration-=levels[1];if(duration<1)duration=1;
   if(++p->wait>=duration){p->stage=2;p->wait=0;p->ticket=next_ticket();}
  }else if(p->stage==2 && nurses>0){
   int duration=5+disease*3+(severity-1)*2+(w>=0?nurseFat[w]/20:0);
   duration-=levels[1];if(duration<1)duration=1;
   if(++p->wait>=duration){money+=150+disease*50+(severity-1)*25+(p->wealth?100:0)+(p->vip?500:0);money+= (150+disease*50+(severity-1)*25+(p->wealth?100:0)+(p->vip?500:0))*levels[3]*10/100;treated++;
    if(p->vip)eventmsg(8);
    audio_event(AUDIO_CURED);
    reputation+=1+disease+severity/2+(p->vip?5:0);if(reputation>100)reputation=100;p->stage=3;p->wait=0;}
  }
 }
 for(int i=0;i<doctors;i++)if(!db[i] && docFat[i])docFat[i]--;
 for(int i=0;i<nurses;i++)if(!nb[i] && nurseFat[i])nurseFat[i]--;

}

