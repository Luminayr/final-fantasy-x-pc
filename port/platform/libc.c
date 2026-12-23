/* The C library of the game: newlib and libgcc functions, which the game calls by their address names. Where the result
 * could depend on the host (rand, qsort) this is the original algorithm. sin, cos and so on are in port/libm. */
#include "platform.h"
#include "ffx/host_hooks.h"
#include <ctype.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- output ----
 * `long` has 64 bits on the EE: %ld and %lx become %lld and %llx. */
static void translate(char *out, size_t size, const char *format)
{
    size_t n = 0;

    while (*format && n + 3 < size) {
        out[n++] = *format;
        if (*format++ != '%') {
            continue;
        }
        while (*format && strchr("-+ #0123456789.*h", *format) && n + 3 < size) {
            out[n++] = *format++;
        }
        if (*format == 'l') {
            out[n++] = 'l';
            out[n++] = 'l';
            format += format[1] == 'l' ? 2 : 1;
        }
        if (*format) {
            out[n++] = *format++;
        }
    }
    out[n] = 0;
}

static int print(char *out, size_t size, const char *format, va_list ap)
{
    char converted[1024];

    translate(converted, sizeof(converted), format);
    return vsnprintf(out, size, converted, ap);
}

void saHostPrint(const char *text)
{
    fputs(text, stdout);
}

/* printf */
int func_002EF240(const char *format, ...)
{
    char text[4096];
    va_list ap;
    int n;

    va_start(ap, format);
    n = print(text, sizeof(text), format, ap);
    va_end(ap);
    if (g_SaPrintfHook) {
        ((void (*)(const char *, ...))g_SaPrintfHook)("%s", text);
    } else {
        saHostPrint(text);
    }
    return n;
}

/* fprintf. The game has no file but the error output */
int func_002ED6A0(void *file, const char *format, ...)
{
    char text[4096];
    va_list ap;
    int n;

    (void)file;
    va_start(ap, format);
    n = print(text, sizeof(text), format, ap);
    va_end(ap);
    fputs(text, stderr);
    return n;
}

/* sprintf. The size of the buffer is not known, as in the original */
int func_002F0008(char *out, const char *format, ...)
{
    va_list ap;
    int n;

    va_start(ap, format);
    n = print(out, 0x10000, format, ap);
    va_end(ap);
    return n;
}

int func_002F46B0(char *out, const char *format, va_list ap)
{
    return print(out, 0x10000, format, ap);
}

void serialPutchar(int c)
{
    putchar(c);
}

/* fopen, fclose: files of the debug host, which does not exist */
void *func_002ED670(const char *name, const char *mode)
{
    (void)name, (void)mode;
    FFX_STUB("fopen", "there is no debug host");
    return 0;
}

int func_002ED128(void *file)
{
    (void)file;
    return -1;
}

/* ---- program ---- */

void func_002E9C18(void)      /* __main: constructors, of which there are none */
{
}

void func_002EA328(int status)
{
    ffxLog("exit(%d)", status);
    ffxStop("the program called exit");
    exit(status);
}

/* ---- strings and memory ---- */

int func_002ED098(const char *s) { return atoi(s); }
long long func_002ED0C0(const char *s) { return strtoll(s, 0, 10); }
void func_002ED0E0(void *p, u32 n) { memset(p, 0, n); }
int func_002EEE88(const void *a, const void *b, u32 n) { return memcmp(a, b, n); }
void *func_002EEF1C(void *to, const void *from, u32 n) { return memmove(to, from, n); }
void *func_002EEFCC(void *to, const void *from, u32 n) { return memmove(to, from, n); }
void *func_002EF0D0(void *p, int c, u32 n) { return memset(p, c, n); }
char *func_002F032C(char *to, const char *from) { return strcat(to, from); }
char *func_002F0458(const char *s, int c) { return strchr(s, c); }
int func_002F05E8(const char *a, const char *b) { return strcmp(a, b); }
char *func_002F072C(char *to, const char *from) { return strcpy(to, from); }
int func_002F0840(const char *s) { return (int)strlen(s); }
int func_002F0A58(const char *a, const char *b, u32 n) { return strncmp(a, b, n); }
char *func_002F0C10(char *to, const char *from, u32 n) { return strncpy(to, from, n); }
char *func_002F0DD0(const char *s, int c) { return strrchr(s, c); }
int func_002F2110(int c) { return c >= 'A' && c <= 'Z' ? c + 0x20 : c; }      /* tolower */
int func_002F2130(int c) { return c >= 'a' && c <= 'z' ? c - 0x20 : c; }      /* toupper */

int func_002F0978(const char *a, const char *b, u32 n)      /* strncasecmp */
{
    for (; n; n--, a++, b++) {
        int x = func_002F2110((u8)*a), y = func_002F2110((u8)*b);

        if (x != y || !x) {
            return x - y;
        }
    }
    return 0;
}

/* ---- random numbers ---- */

static u32 s_Random = 1;

void func_002EFD68(u32 seed)
{
    s_Random = seed;
}

int func_002EFD78(void)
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

void func_002EF340(void *array, u32 n, u32 size, Compare cmp)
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
            func_002EF340(a, (u32)(r / es), size, cmp);
        }
        if ((r = pd - pc) <= es) {
            return;
        }
        a = pn - r;
        n = (u32)(r / es);
    }
}

/* ---- 64-bit integers and double, which the EE does in software (libgcc) ---- */

long long func_002E9C38(long long a, long long b)
{
    if (b == 0) {
        ffxFatal("64-bit division by zero");
    }
    return b == -1 ? (long long)-(u64)a : a / b;
}

long long func_002EAC30(long long a, long long b) { return (long long)((u64)a * (u64)b); }

/* Conversions saturate: C leaves the result undefined when the value does not fit, and hosts differ. NaN gives 0. */
static long long saturate(double v, double low, double high, long long least, long long most)
{
    return v != v ? 0 : v <= low ? least : v >= high ? most : (long long)v;
}

u64 func_002EA358(float v) { return v >= 9223372036854775808.0f ? (u64)(v - 9223372036854775808.0f) + (1ULL << 63) : (u64)(long long)v; }
double func_002EBBB0(double a, double b) { return a + b; }
double func_002EBC08(double a, double b) { return a - b; }
double func_002EBC70(double a, double b) { return a * b; }
double func_002EBF18(double a, double b) { return a / b; }
int func_002EC198(double a, double b) { return a == b ? 0 : a < b ? -1 : 1; }      /* 1 if one is NaN */
double func_002EC1E8(int v) { return v; }
int func_002EC2A0(double v) { return (int)saturate(v, -2147483648.0, 2147483647.0, -2147483647 - 1, 2147483647); }
u32 func_002EC338(double v) { return (u32)saturate(v, 0.0, 4294967295.0, 0, 0xFFFFFFFFu); }
float func_002EC440(double v) { return (float)v; }
u32 func_002ECF38(float v) { return (u32)saturate(v, 0.0, 4294967295.0, 0, 0xFFFFFFFFu); }
double func_002ED038(float v) { return v; }

/* __errno */
int *func_002ED118(void)
{
    static int s_Errno;

    return &s_Errno;
}
