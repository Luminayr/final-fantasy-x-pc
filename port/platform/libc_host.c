/* The part of the game's C library that uses the host's. libc.c cannot include the host's headers: there `strlen` is the game's. */
#include "platform.h"
#include "libc_host.h"
#include "ffx/host_hooks.h"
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

int ffxFormat(char *out, size_t size, const char *format, va_list ap)
{
    char converted[1024];

    translate(converted, sizeof(converted), format);
    return vsnprintf(out, size, converted, ap);
}

void saHostPrint(const char *text)
{
    fputs(text, stdout);
}

void ffxPrintError(const char *text)
{
    fputs(text, stderr);
}

void serialPutchar(int c)
{
    putchar(c);
}

void func_002EA328(int status)      /* exit */
{
    ffxLog("exit(%d)", status);
    ffxStop("the program called exit");
    exit(status);
}
