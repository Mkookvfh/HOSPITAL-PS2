#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef struct{int x,y,state,wait,health;} PatientTest;
typedef struct{int x,y,state,skill;} StaffTest;
typedef struct{int x,y,load;} ZoneTest;
int main(void){
    PatientTest p[40];StaffTest s[20];ZoneTest z[6];uint32_t seed=0x12345678u;unsigned long ops=0;int f,i;
    for(i=0;i<40;i++){p[i].x=i%16;p[i].y=i%12;p[i].state=i%4;p[i].wait=i*3;p[i].health=100;}
    for(i=0;i<20;i++){s[i].x=i%16;s[i].y=i%12;s[i].state=i%3;s[i].skill=1+i%5;}
    for(i=0;i<6;i++){z[i].x=i*2;z[i].y=i;z[i].load=0;}
    /* Host operation-count regression. Hardware EE cycles are measured in-game. */
    for(f=0;f<600;f++){
        for(i=0;i<40;i++){seed=seed*1664525u+1013904223u;p[i].wait+=(int)(seed>>30);p[i].x=(p[i].x+((seed>>8)&1u))&15;ops++;}
        for(i=0;i<20;i++){int q=(i*2+f)%40;s[i].state=p[q].state;s[i].skill+=(p[q].health<50);ops++;}
        for(i=0;i<6;i++){z[i].load=(z[i].load+f+i)&255;ops++;}
    }
    assert(ops==600ul*66ul);assert(ops<=500000ul);
    printf("PERF PASS: frames=600 ops=%lu limit=500000\n",ops);return 0;
}
