/* Q16.16 fixed point. Do not use float — use fix16_t. */
#ifndef FIXEDMATH_H
#define FIXEDMATH_H
#include <stdint.h>
typedef int32_t s32;
typedef int64_t s64;
typedef s32 fix16_t;
#define FIX16_ONE ((fix16_t)65536)
#define FIX16_PI ((fix16_t)205887)
extern const fix16_t fix16_sin_lut[256];
extern const fix16_t fix16_cos_lut[256];
fix16_t fix16_mul(fix16_t a, fix16_t b);
fix16_t fix16_div(fix16_t a, fix16_t b);
fix16_t fix16_from_int(s32 value);
s32 fix16_to_int(fix16_t value);
fix16_t fix16_sin_u8(uint8_t angle);
fix16_t fix16_cos_u8(uint8_t angle);
#endif
