/* The C library of the game: newlib and libgcc functions. Where the result could depend on the host (rand, qsort) this is the
 * original algorithm. sin, cos and so on are in port/libm.
 *
 * The functions have the names that the game calls them by. The build puts port/include/game_libc.h before this file, as before
 * the game's: `rand` is ffx_rand, and the host's own rand stays as it is for SDL and the platform layer. So this file must not
 * include headers of the host; __builtin_strlen is the host's strlen, and libc_host.c does the rest. */
#include "platform.h"
#include "libc_host.h"
#include "ffx/host_hooks.h"

/* ---- output ---- */

int printf(const char *format, ...)
{
    char text[4096];
    va_list ap;
    int n;

    va_start(ap, format);
    n = ffxFormat(text, sizeof(text), format, ap);
    va_end(ap);
    if (g_SaPrintfHook) {
        ((void (*)(const char *, ...))g_SaPrintfHook)("%s", text);
    } else {
        saHostPrint(text);
    }
    return n;
}

/* The game has no file but the error output */
int fprintf(void *file, const char *format, ...)
{
    char text[4096];
    va_list ap;
    int n;

    (void)file;
    va_start(ap, format);
    n = ffxFormat(text, sizeof(text), format, ap);
    va_end(ap);
    ffxPrintError(text);
    return n;
}

/* The size of the buffer is not known, as in the original */
int sprintf(char *out, const char *format, ...)
{
    va_list ap;
    int n;

    va_start(ap, format);
    n = ffxFormat(out, 0x10000, format, ap);
    va_end(ap);
    return n;
}

int vprintf(const char *format, va_list ap)
{
    char text[4096];
    int n = ffxFormat(text, sizeof(text), format, ap);

    saHostPrint(text);
    return n;
}

int vsprintf(char *out, const char *format, va_list ap)
{
    return ffxFormat(out, 0x10000, format, ap);
}

/* Files of the debug host, which does not exist */
void *fopen(const char *name, const char *mode)
{
    (void)name, (void)mode;
    FFX_STUB("fopen", "there is no debug host");
    return 0;
}

int fclose(void *file)
{
    (void)file;
    return -1;
}

/* ---- program ---- */

void __main(void)      /* constructors, of which there are none */
{
}

/* ---- strings and memory ---- */

long long atol(const char *s)      /* `long` has 64 bits on the EE */
{
    const u64 most = 0x7FFFFFFFFFFFFFFFULL;
    u64 v = 0;
    int minus;

    while (*s == ' ' || (*s >= '\t' && *s <= '\r')) {
        s++;
    }
    minus = *s == '-';
    if (*s == '-' || *s == '+') {
        s++;
    }
    for (; *s >= '0' && *s <= '9'; s++) {
        u32 digit = *s - '0';

        v = v > (most + minus - digit) / 10 ? most + minus : v * 10 + digit;
    }
    return (long long)(minus ? 0 - v : v);
}

int atoi(const char *s) { return (int)atol(s); }
void bzero(void *p, size_t n) { __builtin_memset(p, 0, n); }
int memcmp(const void *a, const void *b, size_t n) { return __builtin_memcmp(a, b, n); }
void *memcpy(void *to, const void *from, size_t n) { return __builtin_memmove(to, from, n); }
void *memmove(void *to, const void *from, size_t n) { return __builtin_memmove(to, from, n); }
void *memset(void *p, int c, size_t n) { return __builtin_memset(p, c, n); }
char *strcat(char *to, const char *from) { return __builtin_strcat(to, from); }
char *strchr(const char *s, int c) { return __builtin_strchr(s, c); }
int strcmp(const char *a, const char *b) { return __builtin_strcmp(a, b); }
char *strcpy(char *to, const char *from) { return __builtin_strcpy(to, from); }
size_t strlen(const char *s) { return __builtin_strlen(s); }
int strncmp(const char *a, const char *b, size_t n) { return __builtin_strncmp(a, b, n); }
char *strncpy(char *to, const char *from, size_t n) { return __builtin_strncpy(to, from, n); }
char *strrchr(const char *s, int c) { return __builtin_strrchr(s, c); }
int tolower(int c) { return c >= 'A' && c <= 'Z' ? c + 0x20 : c; }
int toupper(int c) { return c >= 'a' && c <= 'z' ? c - 0x20 : c; }

int strncasecmp(const char *a, const char *b, size_t n)
{
    for (; n; n--, a++, b++) {
        int x = tolower((u8)*a), y = tolower((u8)*b);

        if (x != y || !x) {
            return x - y;
        }
    }
    return 0;
}

/* ---- random numbers ---- */

static u32 s_Random = 1;

void srand(u32 seed)
{
    s_Random = seed;
}

int rand(void)
{
    s_Random = s_Random * 1103515245 + 12345;
    return s_Random & 0x7FFFFFFF;
}

/* ---- qsort ----
 * newlib's (Bentley and McIlroy): elements that compare equal have to end in the same order on every host. */
typedef int (*Compare)(const void *, const void *);

static void swap(char *a, char *b, size_t n)
{
    while (n--) {
        char t = *a;

        *a++ = *b;
        *b++ = t;
    }
}

static char *median(char *a, char *b, char *c, Compare cmp)
{
    return cmp(a, b) < 0 ? (cmp(b, c) < 0 ? b : (cmp(a, c) < 0 ? c : a)) : (cmp(b, c) > 0 ? b : (cmp(a, c) < 0 ? a : c));
}

static void insertion(char *a, char *end, size_t es, Compare cmp)
{
    char *pm, *pl;

    for (pm = a + es; pm < end; pm += es) {
        for (pl = pm; pl > a && cmp(pl - es, pl) > 0; pl -= es) {
            swap(pl, pl - es, es);
        }
    }
}

void qsort(void *array, size_t n, size_t size, Compare cmp)
{
    char *a = array, *pa, *pb, *pc, *pd, *pl, *pm, *pn;
    size_t es = size, d, r;
    int order, swapped;

    for (;;) {
        swapped = 0;
        pn = a + n * es;
        if (n < 7) {
            insertion(a, pn, es, cmp);
            return;
        }
        pm = a + (n / 2) * es;
        if (n > 7) {
            pl = a;
            pn = a + (n - 1) * es;
            if (n > 40) {
                d = (n / 8) * es;
                pl = median(pl, pl + d, pl + 2 * d, cmp);
                pm = median(pm - d, pm, pm + d, cmp);
                pn = median(pn - 2 * d, pn - d, pn, cmp);
            }
            pm = median(pl, pm, pn, cmp);
        }
        swap(a, pm, es);
        pa = pb = a + es;
        pc = pd = a + (n - 1) * es;
        for (;;) {
            while (pb <= pc && (order = cmp(pb, a)) <= 0) {
                if (order == 0) {
                    swapped = 1;
                    swap(pa, pb, es);
                    pa += es;
                }
                pb += es;
            }
            while (pb <= pc && (order = cmp(pc, a)) >= 0) {
                if (order == 0) {
                    swapped = 1;
                    swap(pc, pd, es);
                    pd -= es;
                }
                pc -= es;
            }
            if (pb > pc) {
                break;
            }
            swap(pb, pc, es);
            swapped = 1;
            pb += es;
            pc -= es;
        }
        pn = a + n * es;
        if (!swapped) {
            insertion(a, pn, es, cmp);
            return;
        }
        r = pa - a < pb - pa ? pa - a : pb - pa;
        swap(a, pb - r, r);
        r = pd - pc < pn - pd - (ptrdiff_t)es ? (size_t)(pd - pc) : (size_t)(pn - pd) - es;
        swap(pb, pn - r, r);
        if ((r = pb - pa) > es) {
            qsort(a, r / es, size, cmp);
        }
        if ((r = pd - pc) <= es) {
            return;
        }
        a = pn - r;
        n = r / es;
    }
}

/* ---- 64-bit integers and double, which the EE does in software (libgcc) ---- */

long long __divdi3(long long a, long long b)
{
    if (b == 0) {
        ffxFatal("64-bit division by zero");
    }
    return b == -1 ? (long long)-(u64)a : a / b;
}

long long __muldi3(long long a, long long b) { return (long long)((u64)a * (u64)b); }

/* Conversions saturate: C leaves the result undefined when the value does not fit, and hosts differ. NaN gives 0. */
static long long saturate(double v, double low, double high, long long least, long long most)
{
    return v != v ? 0 : v <= low ? least : v >= high ? most : (long long)v;
}

u64 __fixunssfdi(float v) { return v >= 9223372036854775808.0f ? (u64)(v - 9223372036854775808.0f) + (1ULL << 63) : (u64)(long long)v; }
double dpadd(double a, double b) { return a + b; }
double dpsub(double a, double b) { return a - b; }
double dpmul(double a, double b) { return a * b; }
double dpdiv(double a, double b) { return a / b; }
int dpcmp(double a, double b) { return a == b ? 0 : a < b ? -1 : 1; }      /* 1 if one is NaN */
double litodp(int v) { return v; }
int dptoli(double v) { return (int)saturate(v, -2147483648.0, 2147483647.0, -2147483647 - 1, 2147483647); }
u32 dptoul(double v) { return (u32)saturate(v, 0.0, 4294967295.0, 0, 0xFFFFFFFFu); }
float dptofp(double v) { return (float)v; }
u32 fptoui(float v) { return (u32)saturate(v, 0.0, 4294967295.0, 0, 0xFFFFFFFFu); }
double fptodp(float v) { return v; }

int *__errno(void)
{
    static int s_Errno;

    return &s_Errno;
}
