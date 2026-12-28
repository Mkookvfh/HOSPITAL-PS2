#ifndef MEMPOOL_H
#define MEMPOOL_H
typedef enum { PATIENT_POOL=0, STAFF_POOL, ROOM_POOL, ITEM_POOL, PATH_POOL, ANNOUNCER_POOL, MEMPOOL_COUNT } PoolType;
void mempool_init(void);
void *pool_alloc(PoolType type);
int pool_free(PoolType type,void *ptr);
unsigned int pool_used(PoolType type);
unsigned int pool_peak(PoolType type);
unsigned int pool_capacity(PoolType type);
unsigned int pool_block_size(PoolType type);
unsigned int pool_total_bytes(void);
void pool_debug_report(void);
int pool_shutdown_check(void);
#endif
