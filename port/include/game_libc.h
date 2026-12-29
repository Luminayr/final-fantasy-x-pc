/* No include guard: game_libc_end.h ends it, and it can start again.
 *
 * The game's C library is port/platform/libc.c and port/libm. Its functions have the names of the host's, so in the game's files
 * they get a prefix: `rand` is ffx_rand. The build puts this header before every file of the game, the overlays and the library
 * itself (-include), and the host's functions stay as they are for SDL and the platform layer. Members and variables with these
 * names are renamed with them, which changes nothing.
 *
 * The platform layer needs the host's functions, and some headers of the game declare the game's. It includes them like this:
 *   #include "game_libc.h"
 *   #include "ffx/..."
 *   #include "game_libc_end.h"
 * and calls the game's function as ffx_sprintf, if it has to. */

/* port/platform/libc.c */
#ifndef FFX_PARTIAL_EE
#define FFX_PARTIAL_EE 1
#endif
#define printf              ffx_printf
#define fprintf             ffx_fprintf
#define sprintf             ffx_sprintf
#define vprintf             ffx_vprintf
#define vsprintf            ffx_vsprintf
#define fopen               ffx_fopen
#define fclose              ffx_fclose
#define __main              ffx___main
#define atol                ffx_atol
#define atoi                ffx_atoi
#define bzero               ffx_bzero
#define memcmp              ffx_memcmp
#define memcpy              ffx_memcpy
#define memmove             ffx_memmove
#define memset              ffx_memset
#define strcat              ffx_strcat
#define strchr              ffx_strchr
#define strcmp              ffx_strcmp
#define strcpy              ffx_strcpy
#define strlen              ffx_strlen
#define strncmp             ffx_strncmp
#define strncpy             ffx_strncpy
#define strrchr             ffx_strrchr
#define tolower             ffx_tolower
#define toupper             ffx_toupper
#define strncasecmp         ffx_strncasecmp
#define srand               ffx_srand
#define rand                ffx_rand
#define qsort               ffx_qsort
#define __divdi3            ffx___divdi3
#define __muldi3            ffx___muldi3
#define __fixunssfdi        ffx___fixunssfdi
#define dpadd               ffx_dpadd
#define dpsub               ffx_dpsub
#define dpmul               ffx_dpmul
#define dpdiv               ffx_dpdiv
#define dpcmp               ffx_dpcmp
#define litodp              ffx_litodp
#define dptoli              ffx_dptoli
#define dptoul              ffx_dptoul
#define dptofp              ffx_dptofp
#define fptoui              ffx_fptoui
#define fptodp              ffx_fptodp
#define __errno             ffx___errno

/* port/libm */
#define __ieee754_acos      ffx___ieee754_acos
#define __ieee754_atan2     ffx___ieee754_atan2
#define __ieee754_fmod      ffx___ieee754_fmod
#define __ieee754_pow       ffx___ieee754_pow
#define __ieee754_rem_pio2  ffx___ieee754_rem_pio2
#define __ieee754_sqrt      ffx___ieee754_sqrt
#define __ieee754_acosf     ffx___ieee754_acosf
#define __ieee754_atan2f    ffx___ieee754_atan2f
#define __ieee754_fmodf     ffx___ieee754_fmodf
#define __ieee754_rem_pio2f ffx___ieee754_rem_pio2f
#define __ieee754_sqrtf     ffx___ieee754_sqrtf
#define __kernel_cos        ffx___kernel_cos
#define __kernel_rem_pio2   ffx___kernel_rem_pio2
#define __kernel_sin        ffx___kernel_sin
#define __kernel_cosf       ffx___kernel_cosf
#define __kernel_rem_pio2f  ffx___kernel_rem_pio2f
#define __kernel_sinf       ffx___kernel_sinf
#define __kernel_tanf       ffx___kernel_tanf
#define atan                ffx_atan
#define copysign            ffx_copysign
#define cos                 ffx_cos
#define fabs                ffx_fabs
#define finite              ffx_finite
#define floor               ffx_floor
#define isnan               ffx_isnan
#define rint                ffx_rint
#define scalbn              ffx_scalbn
#define sin                 ffx_sin
#define atanf               ffx_atanf
#define copysignf           ffx_copysignf
#define cosf                ffx_cosf
#define fabsf               ffx_fabsf
#define floorf              ffx_floorf
#define isnanf              ffx_isnanf
#define scalbnf             ffx_scalbnf
#define sinf                ffx_sinf
#define tanf                ffx_tanf
#define acos                ffx_acos
#define atan2               ffx_atan2
#define fmod                ffx_fmod
#define pow                 ffx_pow
#define sqrt                ffx_sqrt
#define acosf               ffx_acosf
#define atan2f              ffx_atan2f
#define fmodf               ffx_fmodf
#define sqrtf               ffx_sqrtf
