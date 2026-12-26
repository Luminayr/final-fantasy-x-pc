#ifndef LIBM_H
#define LIBM_H

#include "common.h"

/* Shared by the files of newlib's libm. The build puts port/include/game_libc.h before each file: `sin` is ffx_sin, and the host's own stays as it is. */

/* The constants of newlib's libm, which are read from the original executable. The decomp has them inside the library's own files, so
 * they have no symbols; these are their places. */
#define g_LibmFmodZero ((const double *)EE_ADDR(0x577038))
#define g_LibmTwoOverPi ((const int *)EE_ADDR(0x577218))
#define g_LibmNpio2Hw ((const int *)EE_ADDR(0x577320))
#define g_LibmFmodfZero ((const float *)EE_ADDR(0x5774D8))
#define g_LibmTwoOverPiF ((const int *)EE_ADDR(0x5774E0))
#define g_LibmNpio2Hwf ((const int *)EE_ADDR(0x5777F8))
#define g_LibmKernelCosC6 (*(const double *)EE_ADDR(0x5778E0))
#define g_LibmKernelCosC5 (*(const double *)EE_ADDR(0x5778E8))
#define g_LibmKernelCosC4 (*(const double *)EE_ADDR(0x5778F0))
#define g_LibmKernelCosC3 (*(const double *)EE_ADDR(0x5778F8))
#define g_LibmKernelCosC2 (*(const double *)EE_ADDR(0x577900))
#define g_LibmKernelCosC1 (*(const double *)EE_ADDR(0x577908))
#define g_LibmRemPio2InitJk ((const int *)EE_ADDR(0x577910))
#define g_LibmRemPio2PIo2 ((const double *)EE_ADDR(0x577920))
#define g_LibmRemPio2fInitJk ((const int *)EE_ADDR(0x577A10))
#define g_LibmRemPio2fPIo2 ((const float *)EE_ADDR(0x577A20))
#define g_LibmKernelTanfT ((const float *)EE_ADDR(0x577A88))
#define g_LibmAtanHi ((const double *)EE_ADDR(0x577AC0))
#define g_LibmAtanLo ((const double *)EE_ADDR(0x577AE0))
#define g_LibmAtanCoef ((const double *)EE_ADDR(0x577B00))
#define g_LibmAtanHuge (*(const double *)EE_ADDR(0x577B68))
#define g_LibmFloorHuge (*(const double *)EE_ADDR(0x577B78))
#define g_LibmInfinity ((const double *)EE_ADDR(0x577B80))
#define g_LibmLibVersion (*(const int *)EE_ADDR(0x577B88))
#define g_LibmRintTwo52 ((const double *)EE_ADDR(0x577B90))
#define g_LibmScalbnTiny (*(const double *)EE_ADDR(0x577BC0))
#define g_LibmScalbnHuge (*(const double *)EE_ADDR(0x577BC8))
#define g_LibmAtanfHi ((const float *)EE_ADDR(0x577BD0))
#define g_LibmAtanfLo ((const float *)EE_ADDR(0x577BE0))
#define g_LibmAtanfCoef ((const float *)EE_ADDR(0x577BF0))
#define g_LibmExcNameAcos ((char *)EE_ADDR(0x577C40))
#define g_LibmExcNameAtan2 ((char *)EE_ADDR(0x577C48))
#define g_LibmExcNameFmod ((char *)EE_ADDR(0x577C50))
#define g_LibmExcNamePow ((char *)EE_ADDR(0x577C60))
#define g_LibmExcNameSqrt ((char *)EE_ADDR(0x577C80))
#define g_LibmExcNameAcosf ((char *)EE_ADDR(0x577C90))
#define g_LibmExcNameAtan2f ((char *)EE_ADDR(0x577C98))
#define g_LibmExcNameFmodf ((char *)EE_ADDR(0x577CA0))
#define g_LibmExcNameSqrtf ((char *)EE_ADDR(0x577CB0))

typedef union {
    double value;
    struct {
        u32 lsw;
        u32 msw;
    } parts;
} ieee_double_shape_type;

typedef union {
    float value;
    u32 word;
} ieee_float_shape_type;

#define EXTRACT_WORDS(ix0, ix1, d) \
    do { ieee_double_shape_type ew_u; ew_u.value = (d); (ix0) = ew_u.parts.msw; (ix1) = ew_u.parts.lsw; } while (0)
#define GET_HIGH_WORD(i, d) \
    do { ieee_double_shape_type gh_u; gh_u.value = (d); (i) = gh_u.parts.msw; } while (0)
#define SET_HIGH_WORD(d, v) \
    do { ieee_double_shape_type sh_u; sh_u.value = (d); sh_u.parts.msw = (v); (d) = sh_u.value; } while (0)
#define GET_FLOAT_WORD(i, d) \
    do { ieee_float_shape_type gf_u; gf_u.value = (d); (i) = gf_u.word; } while (0)
#define SET_FLOAT_WORD(d, i) \
    do { ieee_float_shape_type sf_u; sf_u.word = (i); (d) = sf_u.value; } while (0)

double __ieee754_acos(double x);
double __ieee754_atan2(double y, double x);
double __ieee754_fmod(double x, double y);
double __ieee754_pow(double x, double y);
int __ieee754_rem_pio2(double x, double *y);
double __ieee754_sqrt(double x);
float __ieee754_acosf(float x);
float __ieee754_atan2f(float y, float x);
float __ieee754_fmodf(float x, float y);
int __ieee754_rem_pio2f(float x, float *y);
float __ieee754_sqrtf(float x);
double __kernel_cos(double x, double y);
int __kernel_rem_pio2(double *x, double *y, int e0, int nx, int prec, const int *ipio2);
double __kernel_sin(double x, double y, int iy);
float __kernel_cosf(float x, float y);
int __kernel_rem_pio2f(float *x, float *y, int e0, int nx, int prec, const int *ipio2);
float __kernel_sinf(float x, float y, int iy);
float __kernel_tanf(float x, float y, int iy);
double atan(double x);
double copysign(double x, double y);
double cos(double x);
double fabs(double x);
int finite(double x);
double floor(double x);
int isnan(double x);
double rint(double x);
double scalbn(double x, int n);
double sin(double x);
float atanf(float x);
float copysignf(float x, float y);
float cosf(float x);
float fabsf(float x);
float floorf(float x);
int isnanf(float x);
float scalbnf(float x, int n);
float sinf(float x);
float tanf(float x);
double acos(double x);
double atan2(double y, double x);
double fmod(double x, double y);
double pow(double x, double y);
double sqrt(double x);
float acosf(float x);
float atan2f(float y, float x);
float fmodf(float x, float y);
float sqrtf(float x);

/* port/platform/libc.c */
int *__errno(void);
double dpadd(double a, double b);
double dpsub(double a, double b);
double dpmul(double a, double b);
double dpdiv(double a, double b);
int dpcmp(double a, double b);
double fptodp(float v);
float dptofp(double v);

#endif
