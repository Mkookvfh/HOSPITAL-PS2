#include "mempool.h"
#include <assert.h>
#include <stdio.h>
int main(void){void *a,*b;mempool_init();a=pool_alloc(PATIENT_POOL);b=pool_alloc(PATIENT_POOL);assert(a&&b&&a!=b);assert(pool_used(PATIENT_POOL)==2);assert(pool_peak(PATIENT_POOL)==128);assert(pool_free(PATIENT_POOL,a));assert(!pool_free(PATIENT_POOL,a));assert(pool_free(PATIENT_POOL,b));assert(pool_used(PATIENT_POOL)==0);assert(pool_total_bytes()<=16u*1024u);assert(pool_shutdown_check());puts("MEMPOOL PASS");return 0;}
