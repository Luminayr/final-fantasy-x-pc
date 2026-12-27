#ifndef FFX_GEOMETRY_MATH_H
#define FFX_GEOMETRY_MATH_H

#include "gs.h"
#include "../platform/platform.h"
#include <math.h>
#include <string.h>
#if defined(__aarch64__)
#include <arm_neon.h>
#endif

typedef float F4 __attribute__((vector_size(16)));
typedef s32 I4 __attribute__((vector_size(16)));

enum { X = 8, Y = 4, Z = 2, W = 1 };      /* bits of the dest field */

#define SPLAT(x) ((F4){ (x), (x), (x), (x) })

/* ---- the host's floating point unit ---- */

#if defined(__aarch64__)
static inline u64 setMode(void)
{
    u64 old, mode;

    __asm__ volatile("mrs %0, fpcr" : "=r"(old));
    mode = (old & ~0x3C00000ull) | 1ull << 24 | 3ull << 22;      /* denormals are 0, round to zero */
    __asm__ volatile("msr fpcr, %0" : : "r"(mode));
    return old;
}

static inline void restoreMode(u64 old)
{
    __asm__ volatile("msr fpcr, %0" : : "r"(old));
}
#elif defined(__x86_64__) || defined(_M_X64)
#include <immintrin.h>
static inline u64 setMode(void)
{
    u32 old = _mm_getcsr();

    _mm_setcsr(old | 0xE040);
    return old;
}

static inline void restoreMode(u64 old)
{
    _mm_setcsr((u32)old);
}
#else
static inline u64 setMode(void)
{
    return 0;
}

static inline void restoreMode(u64 old)
{
    (void)old;
}
#endif

/* ---- arithmetic ---- */

/* Exponent 255 becomes the largest number: as integers, positive numbers grow with the bits, and so do negative ones if the
 * bits are unsigned. */
static inline F4 finite4(F4 v)
{
#if defined(__aarch64__)
    uint32x4_t bits = vreinterpretq_u32_s32(vminq_s32((int32x4_t)v, vdupq_n_s32(0x7F7FFFFF)));

    return (F4)vminq_u32(bits, vdupq_n_u32(0xFF7FFFFF));
#else
    I4 bits = (I4)v, special = (bits & 0x7F800000) == 0x7F800000;

    return (F4)((bits & ~special) | (((bits & (s32)0x80000000) | 0x7F7FFFFF) & special));
#endif
}

static inline float finite1(float v)
{
    u32 bits;

    memcpy(&bits, &v, 4);
    if ((bits & 0x7F800000) == 0x7F800000) {
        bits = (bits & 0x80000000u) | 0x7F7FFFFF;
        memcpy(&v, &bits, 4);
    }
    return v;
}

/* NaN -> 0, +/-Inf -> +/-FLT_MAX (used when ffxFeatures.fixFpuClamp is active). */
static inline float safeFinite1(float v)
{
    return isnan(v) ? 0.0f : finite1(v);
}

static inline F4 safeFinite4(F4 v)
{
    for (int i = 0; i < 4; i++) {
        v[i] = safeFinite1(v[i]);
    }
    return v;
}

static inline float largest(float sign)
{
    return signbit(sign) ? -3.40282347e+38f : 3.40282347e+38f;
}

static inline float geometryQuotient(float a, float b)
{
    a = finite1(a);
    b = finite1(b);
    if (fabsf(b) < 1.17549435e-38f) {
        return largest(signbit(a) != signbit(b) ? -1.0f : 1.0f);
    }
    return finite1(a / b);
}

static inline F4 blend(F4 old, F4 new, u32 dest)
{
    static const I4 masks[16] = {
        { 0, 0, 0, 0 }, { 0, 0, 0, -1 }, { 0, 0, -1, 0 }, { 0, 0, -1, -1 }, { 0, -1, 0, 0 }, { 0, -1, 0, -1 }, { 0, -1, -1, 0 },
        { 0, -1, -1, -1 }, { -1, 0, 0, 0 }, { -1, 0, 0, -1 }, { -1, 0, -1, 0 }, { -1, 0, -1, -1 }, { -1, -1, 0, 0 },
        { -1, -1, 0, -1 }, { -1, -1, -1, 0 }, { -1, -1, -1, -1 },
    };
    I4 mask = masks[dest];

    return (F4)(((I4)new & mask) | ((I4)old & ~mask));
}

static inline F4 convertToInt(F4 v, int fraction)
{
    static const float scales[16] = { [0] = 1, [4] = 16, [12] = 4096, [15] = 32768 };
    I4 r, high, low;

    v = finite4(v) * SPLAT(scales[fraction]);
    high = v >= SPLAT(2147483648.0f);
    low = v <= SPLAT(-2147483648.0f);
    v = (F4)((I4)v & ~(high | low));
    r = __builtin_convertvector(v, I4);
    return (F4)(r | (high & 0x7FFFFFFF) | (low & (s32)0x80000000));
}

static inline F4 convertToFloat(F4 v, int fraction)
{
    static const float scales[16] = { [0] = 1, [4] = 1.0f / 16, [12] = 1.0f / 4096, [15] = 1.0f / 32768 };

    return __builtin_convertvector((I4)v, F4) * SPLAT(scales[fraction]);
}

#endif
