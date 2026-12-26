#ifndef FFX_LIBC_HOST_H
#define FFX_LIBC_HOST_H

/* What libc.c takes from libc_host.c */
#include <stdarg.h>
#include <stddef.h>

typedef __SIZE_TYPE__ size_t;      /* for tools/gen_overlays.py, which reads libc.c without the compiler's own headers */

int ffxFormat(char *out, size_t size, const char *format, va_list ap);      /* vsnprintf for a format of the EE */
void ffxPrintError(const char *text);

#endif
