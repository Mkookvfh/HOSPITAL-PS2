#include "mempool.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <assert.h>
#ifndef MEMPOOL_DEBUG
#define MEMPOOL_DEBUG 0
#endif
#define PB 128
#define SB 48
#define RB 96
#define IB 8
#define XB 8
typedef union { long long align; void *ptr; unsigned char data[PB]; } PatientSlot;
typedef union { long long align; void *ptr; unsigned char data[SB]; } StaffSlot;
typedef union { long long align; void *ptr; unsigned char data[RB]; } RoomSlot;
typedef union { long long align; void *ptr; unsigned char data[IB]; } ItemSlot;
typedef union { long long align; void *ptr; unsigned char data[XB]; } SmallSlot;
static PatientSlot patients[40];
static StaffSlot staff[32];
static RoomSlot rooms[64];
static ItemSlot items[256];
static SmallSlot paths[64], announcers[16];
typedef struct { unsigned int cap,bytes,used,peak; } State;
static State state[MEMPOOL_COUNT]={{40,PB,0,0},{32,SB,0,0},{64,RB,0,0},{256,IB,0,0},{64,XB,0,0},{16,XB,0,0}};
static unsigned char occupied[MEMPOOL_COUNT][256];
static void *base(PoolType t){
    switch(t){case PATIENT_POOL:return patients;case STAFF_POOL:return staff;case ROOM_POOL:return rooms;case ITEM_POOL:return items;case PATH_POOL:return paths;case ANNOUNCER_POOL:return announcers;default:return 0;}
}
void mempool_init(void){unsigned int i;memset(occupied,0,sizeof(occupied));for(i=0;i<MEMPOOL_COUNT;i++){state[i].used=0;state[i].peak=0;}}
void *pool_alloc(PoolType t){
    unsigned int i;unsigned char *p;State *s;
    if((unsigned int)t>=MEMPOOL_COUNT)return 0;s=&state[t];p=(unsigned char*)base(t);
    for(i=0;i<s->cap;i++)if(!occupied[t][i]){
        occupied[t][i]=1;s->used++;if(s->used>s->peak)s->peak=s->used;
#if MEMPOOL_DEBUG
        if(s->used* s->bytes>s->cap*s->bytes/2)printf("[POOL] %u >50%%: %u/%u bytes\n",(unsigned)t,s->used*s->bytes,s->cap*s->bytes);
#endif
        memset(p+i*s->bytes,0,s->bytes);return p+i*s->bytes;
    }return 0;
}
int pool_free(PoolType t,void *ptr){
    unsigned char *p;uintptr_t off;unsigned int i;
    if((unsigned int)t>=MEMPOOL_COUNT||!ptr)return 0;p=(unsigned char*)base(t);
    if((unsigned char*)ptr<p)return 0;off=(uintptr_t)((unsigned char*)ptr-p);
    if(off>=(uintptr_t)state[t].cap*state[t].bytes||off%state[t].bytes)return 0;
    i=(unsigned int)(off/state[t].bytes);
#if MEMPOOL_DEBUG
    assert(occupied[t][i]&&"double free in static pool");
#endif
    if(!occupied[t][i])return 0;occupied[t][i]=0;if(state[t].used)state[t].used--;return 1;
}
unsigned int pool_used(PoolType t){return (unsigned int)t<MEMPOOL_COUNT?state[t].used:0;}
unsigned int pool_peak(PoolType t){return (unsigned int)t<MEMPOOL_COUNT?state[t].peak*state[t].bytes:0;}
unsigned int pool_capacity(PoolType t){return (unsigned int)t<MEMPOOL_COUNT?state[t].cap:0;}
unsigned int pool_block_size(PoolType t){return (unsigned int)t<MEMPOOL_COUNT?state[t].bytes:0;}
unsigned int pool_total_bytes(void){unsigned int i,n=0;for(i=0;i<MEMPOOL_COUNT;i++)n+=state[i].cap*state[i].bytes;return n;}
void pool_debug_report(void){
#if MEMPOOL_DEBUG
    unsigned int i;for(i=0;i<MEMPOOL_COUNT;i++)printf("[POOL] %u used=%u peak=%u bytes budget=%u\n",i,state[i].used,pool_peak((PoolType)i),state[i].cap*state[i].bytes);
#endif
}
int pool_shutdown_check(void){
    unsigned int i,j;int clean=1;for(i=0;i<MEMPOOL_COUNT;i++)for(j=0;j<state[i].cap;j++)if(occupied[i][j])clean=0;
#if MEMPOOL_DEBUG
    assert(clean&&"static pool leak at shutdown");
#endif
    return clean;
}
