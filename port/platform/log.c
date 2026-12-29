/* Messages of the platform layer, and the list of functions that do nothing. */
#include "platform.h"
#include "crash_report.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

static FfxStub *s_Stubs;

static void print(const char *format, va_list ap)
{
    char buf[1024];
    int n;

    fflush(stdout);
    n = snprintf(buf, sizeof(buf), "[ffx %u] ", ffxVsyncCount);
    if (n > 0 && (size_t)n < sizeof(buf)) {
        int m = vsnprintf(buf + n, sizeof(buf) - (size_t)n, format, ap);
        if (m > 0) {
            size_t total = (size_t)n + (size_t)m;
            if (total >= sizeof(buf) - 1) {
                total = sizeof(buf) - 2;
            }
            buf[total++] = '\n';
            buf[total] = 0;
            fwrite(buf, 1, total, stderr);
            ffxCrashLogAppend(buf, total);
            return;
        }
    }
    fprintf(stderr, "[ffx %u] ", ffxVsyncCount);
    vfprintf(stderr, format, ap);
    fputc('\n', stderr);
}

void ffxLog(const char *format, ...)
{
    va_list ap;

    va_start(ap, format);
    print(format, ap);
    va_end(ap);
}

void ffxFatal(const char *format, ...)
{
    va_list ap;

    va_start(ap, format);
    print(format, ap);
    va_end(ap);
    abort();
}

void ffxStubCalled(FfxStub *stub)
{
    if (stub->calls++ == 0) {
        stub->next = s_Stubs;
        s_Stubs = stub;
        ffxLog("stub: %s: %s", stub->name, stub->what);
    }
}

void ffxStubSummary(void)
{
    const FfxStub *stub;

    for (stub = s_Stubs; stub; stub = stub->next) {
        ffxLog("stub called %u times: %s: %s", stub->calls, stub->name, stub->what);
    }
}
