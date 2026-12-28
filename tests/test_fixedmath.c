#include "fixedmath.h"
#include <assert.h>
#include <stdio.h>
int main(void){assert(fix16_from_int(2)==131072);assert(fix16_to_int(fix16_from_int(-3))==-3);assert(fix16_mul(fix16_from_int(2),fix16_from_int(3))==fix16_from_int(6));assert(fix16_div(fix16_from_int(8),fix16_from_int(2))==fix16_from_int(4));assert(fix16_sin_u8(0)==0);assert(fix16_cos_u8(0)==FIX16_ONE);assert(fix16_sin_u8(64)>65000);puts("FIXEDMATH PASS");return 0;}
