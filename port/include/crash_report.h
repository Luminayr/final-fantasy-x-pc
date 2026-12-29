#ifndef FFX_CRASH_REPORT_H
#define FFX_CRASH_REPORT_H

#include <stddef.h>

/* Async-signal-safe crash reporter (port/platform/crash_report.c).
 *
 * ffxCrashInstall installs fatal-signal handlers (POSIX: SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT, SIGTRAP on a
 * dedicated 256 KB alternate signal stack; Windows: SetUnhandledExceptionFilter, SIGABRT, CRT invalid-parameter
 * handler, and optional .dmp minidump via dbghelp.dll). Pre-existing handlers (e.g. ASan/UBSan) are preserved and
 * chained after the report is written.
 *
 * Before ffxCrashSetOutput names a folder, reports go to stderr only. Afterwards, each crash writes:
 *   <folder>/ffx-crash-<session>.log  (plus .dmp on Windows)
 *   <folder>/ffx-crash.last           (path of the latest crash report, consumed once on next startup)
 */

enum {
    FFX_CRASH_WATCH_UNSIGNED = 0,
    FFX_CRASH_WATCH_SIGNED = 1,
    FFX_CRASH_WATCH_HEX = 2,
    FFX_CRASH_WATCH_CODE = 3
};

void ffxCrashInstall(const char *version);
void ffxCrashSetOutput(const char *folder, const char *session);
int ffxCrashSetContext(const char *key, const char *value);
int ffxCrashWatch(const char *label, const void *address, int bytes, int kind);
void ffxCrashLogAppend(const char *text, size_t len);
int ffxCrashTakePreviousReport(const char *folder, char *out, unsigned outSize);
void ffxCrashTestTrigger(void);
const char *ffxCrashReportPath(void);

/* Shadow game-state fields updated safely from the main loop for async-signal-safe crash reads. */
extern volatile int ffxCrashEventId;
extern volatile int ffxCrashMapId;
extern volatile int ffxCrashBattleStatus;
extern volatile int ffxCrashMovieMode;
extern volatile int ffxCrashMenuMode;
extern volatile unsigned int ffxCrashOverlayId;

#endif
