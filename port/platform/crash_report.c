/* Async-signal-safe cross-platform crash reporter: see port/include/crash_report.h.
 *
 * Everything touched inside the signal/exception handler is prepared beforehand: output paths, OS/image/version
 * strings, static context key/values, watched addresses, the 16 KB in-memory log ring buffer, the alternate signal
 * stack, and (on POSIX) one warm-up backtrace() call so libunwind/execinfo is already loaded. The handler itself
 * formats integers by hand and writes only via write()/WriteFile().
 */
#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE /* dladdr */
#endif
#include "crash_report.h"
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#include <io.h>
#else
#include <dlfcn.h>
#include <errno.h>
#include <execinfo.h>
#include <fcntl.h>
#include <sys/utsname.h>
#ifdef __APPLE__
#include <sys/ucontext.h>
#else
#include <ucontext.h>
#endif
#include <unistd.h>
#endif

volatile int ffxCrashEventId;
volatile int ffxCrashMapId;
volatile int ffxCrashBattleStatus;
volatile int ffxCrashMovieMode;
volatile int ffxCrashMenuMode;
volatile unsigned int ffxCrashOverlayId;

enum {
    MAX_WATCHES = 32,
    MAX_CONTEXT = 16,
    MAX_FRAMES = 64,
    LOG_RING_BYTES = 16384,
    PATH_BYTES = 4096
};

static struct {
    const char *label;
    const volatile unsigned char *address;
    int bytes;
    int kind;
} s_Watches[MAX_WATCHES];
static int s_WatchCount;

static struct {
    char key[40];
    char value[256];
} s_Context[MAX_CONTEXT];
static int s_ContextCount;

static char s_LogRing[LOG_RING_BYTES];
static size_t s_LogWritePos;
static int s_LogWrapped;

static char s_Version[160] = "unknown";
static char s_OsLine[256] = "unknown";
static char s_ImageLine[PATH_BYTES + 64];
static char s_Session[40];
static char s_StartedLine[64];
static char s_ReportPath[PATH_BYTES];
static char s_MarkerPath[PATH_BYTES];

static _Thread_local volatile sig_atomic_t s_InHandler;
static volatile int s_ReportClaimed;
static volatile int s_ReportDone;
static int s_RawAddresses;
static int s_Installed;

static int claimReport(void) { return __atomic_exchange_n(&s_ReportClaimed, 1, __ATOMIC_ACQ_REL) == 0; }
static void finishReport(void) { __atomic_store_n(&s_ReportDone, 1, __ATOMIC_RELEASE); }
static void sleepBriefly(void);
static void awaitReport(void)
{
    for (int i = 0; i < 500 && !__atomic_load_n(&s_ReportDone, __ATOMIC_ACQUIRE); i++) {
        sleepBriefly();
    }
}

#if defined(__aarch64__) || defined(_M_ARM64)
#define FFX_CRASH_ARCH "arm64"
#elif defined(__x86_64__) || defined(_M_X64)
#define FFX_CRASH_ARCH "x86-64"
#elif defined(__i386__) || defined(_M_IX86)
#define FFX_CRASH_ARCH "x86"
#else
#define FFX_CRASH_ARCH "unknown architecture"
#endif

/* ---- async-signal-safe output primitives ---- */
#ifdef _WIN32
typedef HANDLE Sink;
#define NO_SINK INVALID_HANDLE_VALUE
static void putn(Sink s, const char *text, size_t n)
{
    while (s != NO_SINK && n) {
        DWORD done = 0;
        if (!WriteFile(s, text, (DWORD)(n > 65536 ? 65536 : n), &done, NULL) || !done) {
            return;
        }
        text += done;
        n -= done;
    }
}
#else
typedef int Sink;
#define NO_SINK (-1)
static void putn(Sink s, const char *text, size_t n)
{
    while (s != NO_SINK && n) {
        ssize_t done = write(s, text, n);
        if (done < 0 && errno == EINTR) {
            continue;
        }
        if (done <= 0) {
            return;
        }
        text += done;
        n -= (size_t)done;
    }
}
#endif

static void put(Sink s, const char *text) { putn(s, text, strlen(text)); }

static void putu(Sink s, uint64_t v)
{
    char b[24];
    int i = (int)sizeof(b);

    do {
        b[--i] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    putn(s, b + i, sizeof(b) - (size_t)i);
}

static void putd(Sink s, int64_t v)
{
    if (v < 0) {
        put(s, "-");
        putu(s, (uint64_t)0 - (uint64_t)v);
    } else {
        putu(s, (uint64_t)v);
    }
}

static void putx(Sink s, uint64_t v)
{
    char b[20];
    int i = (int)sizeof(b);

    do {
        b[--i] = "0123456789abcdef"[v & 15];
        v >>= 4;
    } while (v);
    b[--i] = 'x';
    b[--i] = '0';
    putn(s, b + i, sizeof(b) - (size_t)i);
}

/* ---- setup (normal context) ---- */
static void copyText(char *dst, size_t cap, const char *src)
{
    size_t n = src ? strlen(src) : 0;

    if (n >= cap) {
        n = cap - 1;
    }
    if (n) {
        memcpy(dst, src, n);
    }
    dst[n] = 0;
}

int ffxCrashSetContext(const char *key, const char *value)
{
    if (!key || !*key) {
        return 0;
    }
    for (int i = 0; i < s_ContextCount; i++) {
        if (!strcmp(s_Context[i].key, key)) {
            copyText(s_Context[i].value, sizeof(s_Context[i].value), value ? value : "");
            return 1;
        }
    }
    if (s_ContextCount >= MAX_CONTEXT) {
        return 0;
    }
    copyText(s_Context[s_ContextCount].key, sizeof(s_Context[s_ContextCount].key), key);
    copyText(s_Context[s_ContextCount].value, sizeof(s_Context[s_ContextCount].value), value ? value : "");
    s_ContextCount++;
    return 1;
}

int ffxCrashWatch(const char *label, const void *address, int bytes, int kind)
{
    if (s_WatchCount >= MAX_WATCHES || !label || !address) {
        return 0;
    }
    if (kind == FFX_CRASH_WATCH_CODE) {
        bytes = (int)sizeof(void *);
    }
    if (bytes != 1 && bytes != 2 && bytes != 4 && bytes != 8) {
        return 0;
    }
    s_Watches[s_WatchCount].label = label;
    s_Watches[s_WatchCount].address = address;
    s_Watches[s_WatchCount].bytes = bytes;
    s_Watches[s_WatchCount].kind = kind;
    s_WatchCount++;
    return 1;
}

void ffxCrashLogAppend(const char *text, size_t len)
{
    if (!text || !len || s_InHandler) {
        return;
    }
    if (len >= LOG_RING_BYTES) {
        text += len - LOG_RING_BYTES;
        len = LOG_RING_BYTES;
        memcpy(s_LogRing, text, len);
        s_LogWritePos = 0;
        s_LogWrapped = 1;
        return;
    }
    size_t first = LOG_RING_BYTES - s_LogWritePos;
    if (len < first) {
        memcpy(s_LogRing + s_LogWritePos, text, len);
        s_LogWritePos += len;
    } else {
        memcpy(s_LogRing + s_LogWritePos, text, first);
        size_t rest = len - first;
        if (rest) {
            memcpy(s_LogRing, text + first, rest);
        }
        s_LogWritePos = rest;
        s_LogWrapped = 1;
    }
}

const char *ffxCrashReportPath(void) { return s_ReportPath; }

static void joinPath(char *out, const char *folder, const char *name)
{
    size_t n = strlen(folder);
    int slash = n && (folder[n - 1] == '/' || folder[n - 1] == '\\');

    if (snprintf(out, PATH_BYTES, "%s%s%s", folder, slash ? "" : "/", name) >= PATH_BYTES) {
        out[0] = 0;
    }
}

#ifdef _WIN32
static wchar_t s_ReportPathW[PATH_BYTES], s_MarkerPathW[PATH_BYTES], s_DumpPathW[PATH_BYTES];
typedef BOOL(WINAPI *MiniDumpWriteDumpFn)(HANDLE, DWORD, HANDLE, int, void *, void *, void *);
static MiniDumpWriteDumpFn s_MiniDumpWriteDump;
static LPTOP_LEVEL_EXCEPTION_FILTER s_PreviousFilter;
static void widen(wchar_t *out, const char *text)
{
    out[0] = 0;
    if (text && *text && !MultiByteToWideChar(CP_UTF8, 0, text, -1, out, PATH_BYTES)) {
        out[0] = 0;
    }
}
#endif

void ffxCrashSetOutput(const char *folder, const char *stamp)
{
    char name[128];
    time_t now = time(NULL);
    struct tm local;
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    if (stamp && *stamp) {
        copyText(s_Session, sizeof(s_Session), stamp);
    } else {
        strftime(s_Session, sizeof(s_Session), "%Y%m%d-%H%M%S", &local);
    }
    strftime(s_StartedLine, sizeof(s_StartedLine), "%Y-%m-%d %H:%M:%S", &local);
    s_ReportPath[0] = s_MarkerPath[0] = 0;
    if (folder && *folder) {
        snprintf(name, sizeof(name), "ffx-crash-%s.log", s_Session);
        joinPath(s_ReportPath, folder, name);
        joinPath(s_MarkerPath, folder, "ffx-crash.last");
    }
#ifdef _WIN32
    widen(s_ReportPathW, s_ReportPath);
    widen(s_MarkerPathW, s_MarkerPath);
    s_DumpPathW[0] = 0;
    if (folder && *folder) {
        char dump[PATH_BYTES];
        snprintf(name, sizeof(name), "ffx-crash-%s.dmp", s_Session);
        joinPath(dump, folder, name);
        widen(s_DumpPathW, dump);
    }
#endif
}

int ffxCrashTakePreviousReport(const char *folder, char *out, unsigned outSize)
{
    char marker[PATH_BYTES], line[PATH_BYTES];

    if (!folder || !*folder || !out || !outSize) {
        return 0;
    }
    joinPath(marker, folder, "ffx-crash.last");
    FILE *f = marker[0] ? fopen(marker, "r") : NULL;
    if (!f) {
        return 0;
    }
    int got = fgets(line, sizeof(line), f) != NULL;
    fclose(f);
    remove(marker);
    if (!got) {
        return 0;
    }
    line[strcspn(line, "\r\n")] = 0;
    FILE *report = line[0] ? fopen(line, "r") : NULL;
    if (!report) {
        return 0;
    }
    fclose(report);
    copyText(out, outSize, line);
    return 1;
}

/* ---- report writer ---- */
typedef struct {
    const char *what;
    uint64_t code;
    const char *detail;
    int hasAddress;
    uint64_t address;
    uint64_t pc, lr, sp;
    void **frames;
    int frameCount;
} CrashInfo;

static void putCode(Sink s, void *address);
static void putFrames(Sink s, const CrashInfo *c);

static void putContext(Sink s)
{
    if (!s_ContextCount) {
        return;
    }
    put(s, "\nContext:\n");
    for (int i = 0; i < s_ContextCount; i++) {
        put(s, "  ");
        put(s, s_Context[i].key);
        put(s, ": ");
        put(s, s_Context[i].value);
        put(s, "\n");
    }
}

static void putWatches(Sink s)
{
    if (!s_WatchCount) {
        return;
    }
    put(s, "\nGame state:\n");
    for (int i = 0; i < s_WatchCount; i++) {
        uint64_t raw = 0;
        const volatile unsigned char *p = s_Watches[i].address;
        for (int b = 0; b < s_Watches[i].bytes; b++) {
            raw |= (uint64_t)p[b] << (8 * b);
        }
        put(s, "  ");
        put(s, s_Watches[i].label);
        put(s, ": ");
        if (s_Watches[i].kind == FFX_CRASH_WATCH_CODE) {
            putCode(s, (void *)(uintptr_t)raw);
            continue;
        }
        if (s_Watches[i].kind == FFX_CRASH_WATCH_HEX) {
            putx(s, raw);
        } else if (s_Watches[i].kind == FFX_CRASH_WATCH_SIGNED) {
            int shift = 64 - 8 * s_Watches[i].bytes;
            putd(s, shift ? (int64_t)(raw << shift) >> shift : (int64_t)raw);
        } else {
            putu(s, raw);
        }
        put(s, "\n");
    }
}

static void putLogRing(Sink s)
{
    size_t pos = s_LogWritePos;

    if (!s_LogWrapped && pos == 0) {
        return;
    }
    put(s, "\nLast log output:\n");
    if (s_LogWrapped) {
        const char *tail = s_LogRing + pos;
        size_t tailLen = LOG_RING_BYTES - pos;
        const char *nl = memchr(tail, '\n', tailLen);
        if (nl) {
            tailLen -= (size_t)(nl + 1 - tail);
            tail = nl + 1;
        }
        putn(s, tail, tailLen);
        putn(s, s_LogRing, pos);
    } else {
        putn(s, s_LogRing, pos);
    }
}

static void putHeader(Sink s, const CrashInfo *c)
{
    put(s, "Final Fantasy X PC port crash report\n");
    put(s, "Version: "); put(s, s_Version); put(s, "\n");
    put(s, "System: "); put(s, s_OsLine); put(s, ", built for "); put(s, FFX_CRASH_ARCH); put(s, "\n");
    if (s_ImageLine[0]) {
        put(s, "Image: "); put(s, s_ImageLine); put(s, "\n");
    }
    if (s_StartedLine[0]) {
        put(s, "Started: "); put(s, s_StartedLine); put(s, " (local time)\n");
    }
#ifdef _WIN32
    {
        FILETIME now;
        GetSystemTimeAsFileTime(&now);
        uint64_t ticks = ((uint64_t)now.dwHighDateTime << 32) | now.dwLowDateTime;
        put(s, "Crashed: unix time "); putu(s, ticks / 10000000u - 11644473600u); put(s, "\n");
    }
#else
    {
        struct timespec now;
        if (clock_gettime(CLOCK_REALTIME, &now) == 0) {
            put(s, "Crashed: unix time "); putu(s, (uint64_t)now.tv_sec); put(s, "\n");
        }
    }
#endif
    put(s, "\nCrash: "); put(s, c->what);
    if (c->detail) {
        put(s, ", "); put(s, c->detail);
    }
    put(s, "\n");
    if (c->hasAddress) {
        put(s, "Fault address: "); putx(s, c->address); put(s, "\n");
    }
    if (c->pc) { put(s, "pc: "); putCode(s, (void *)(uintptr_t)c->pc); }
    if (c->lr) { put(s, "lr: "); putCode(s, (void *)(uintptr_t)c->lr); }
    if (c->sp) { put(s, "sp: "); putx(s, c->sp); put(s, "\n"); }
}

static void writeReport(const CrashInfo *c, Sink err)
{
    Sink report = NO_SINK;

    if (s_ReportPath[0]) {
#ifdef _WIN32
        report = CreateFileW(s_ReportPathW, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
#else
        report = open(s_ReportPath, O_WRONLY | O_CREAT | O_TRUNC, 0644);
#endif
    }
    if (report != NO_SINK) {
#ifndef _WIN32
        s_RawAddresses = 1;
#endif
        putHeader(report, c);
        putContext(report);
        putWatches(report);
        putFrames(report, c);
        putLogRing(report);
#ifdef _WIN32
        CloseHandle(report);
        HANDLE marker = CreateFileW(s_MarkerPathW, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        put(marker, s_ReportPath); put(marker, "\n");
        if (marker != NO_SINK) {
            CloseHandle(marker);
        }
#else
        Sink marker = open(s_MarkerPath, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        put(marker, s_ReportPath); put(marker, "\n");
        if (marker != NO_SINK) {
            close(marker);
        }
        /* Everything above is already on disk; symbolizing now loses only symbols if loader lock is held. */
        s_RawAddresses = 0;
        put(report, "\nSymbols:\n");
        if (c->pc) { put(report, "pc: "); putCode(report, (void *)(uintptr_t)c->pc); }
        if (c->lr) { put(report, "lr: "); putCode(report, (void *)(uintptr_t)c->lr); }
        putFrames(report, c);
        close(report);
#endif
    }
    put(err, "\n*** CRASH *** ");
    put(err, c->what);
    put(err, report != NO_SINK ? "; crash report written to " : (s_ReportPath[0] ? "; could not write the crash report " : ""));
    put(err, s_ReportPath);
    put(err, "\n");
    putHeader(err, c);
    putContext(err);
    putWatches(err);
    putFrames(err, c);
    put(err, "*** END OF CRASH REPORT ***\n");
}

#ifndef _WIN32
/* ---- POSIX ---- */
static const int s_FatalSignals[] = { SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT, SIGTRAP };
enum { FATAL_COUNT = sizeof(s_FatalSignals) / sizeof(s_FatalSignals[0]) };
static struct sigaction s_Previous[FATAL_COUNT];
static char s_AltStack[256 * 1024];

static void sleepBriefly(void)
{
    struct timespec t = { 0, 10 * 1000 * 1000 };
    nanosleep(&t, NULL);
}

static void putCode(Sink s, void *address)
{
    putx(s, (uint64_t)(uintptr_t)address);
    if (s_RawAddresses) {
        put(s, "\n");
        return;
    }
    put(s, "  ");
    if (!address) {
        put(s, "(null)\n");
        return;
    }
    void *one[1] = { address };
    backtrace_symbols_fd(one, 1, s);
}

static void putFrames(Sink s, const CrashInfo *c)
{
    put(s, "\nBacktrace (");
    putd(s, c->frameCount);
    put(s, " frames, innermost first):\n");
    if (!s_RawAddresses) {
        backtrace_symbols_fd(c->frames, c->frameCount, s);
        return;
    }
    for (int i = 0; i < c->frameCount; i++) {
        put(s, "  #"); putd(s, i); put(s, " "); putCode(s, c->frames[i]);
    }
}

static const char *signalName(int sig)
{
    switch (sig) {
    case SIGSEGV: return "SIGSEGV (invalid memory access)";
    case SIGBUS:  return "SIGBUS (bus error)";
    case SIGILL:  return "SIGILL (illegal instruction)";
    case SIGFPE:  return "SIGFPE (arithmetic exception)";
    case SIGABRT: return "SIGABRT (abort)";
    case SIGTRAP: return "SIGTRAP (trap instruction)";
    default:      return "unknown signal";
    }
}

static const char *codeName(int sig, int code, int fromPid)
{
    if (code == SI_USER) return "sent by kill/raise";
#ifdef __APPLE__
    if (fromPid == 0 && sig == SIGSEGV && code == SEGV_ACCERR) return "access not permitted (or sent by kill)";
#endif
    (void)fromPid;
#ifdef SI_TKILL
    if (code == SI_TKILL) return "sent by tkill/raise";
#endif
    if (sig == SIGSEGV && code == SEGV_MAPERR) return "address not mapped";
    if (sig == SIGSEGV && code == SEGV_ACCERR) return "access not permitted";
    if (sig == SIGBUS && code == BUS_ADRALN)   return "misaligned address";
    if (sig == SIGBUS && code == BUS_ADRERR)   return "nonexistent physical address";
    if (sig == SIGFPE && code == FPE_INTDIV)   return "integer divide by zero";
    if (sig == SIGILL && code == ILL_ILLOPC)   return "illegal opcode";
    return NULL;
}

static void crashHandler(int sig, siginfo_t *info, void *context)
{
    int slot = 0;
    while (slot < FATAL_COUNT && s_FatalSignals[slot] != sig) {
        slot++;
    }
    if (s_InHandler) {
        signal(sig, SIG_DFL);
        raise(sig);
        return;
    }
    s_InHandler = 1;
    const int reporter = claimReport();
    if (!reporter) {
        awaitReport();
    }
    static void *frames[MAX_FRAMES];
    static char what[96];
    CrashInfo c = { 0 };
    {
        char *w = what;
        const char *name = signalName(sig);
        const char *prefix = "signal ";
        while (*prefix) *w++ = *prefix++;
        char digits[8];
        int d = 0, v = sig;
        do { digits[d++] = (char)('0' + v % 10); v /= 10; } while (v && d < 8);
        while (d) *w++ = digits[--d];
        *w++ = ' ';
        while (*name && w < what + sizeof(what) - 1) *w++ = *name++;
        *w = 0;
    }
    c.what = what;
    c.code = (uint64_t)sig;
    c.detail = info ? codeName(sig, info->si_code, (int)info->si_pid) : NULL;
    if (info && sig != SIGABRT) {
        c.hasAddress = 1;
        c.address = (uint64_t)(uintptr_t)info->si_addr;
    }
    ucontext_t *uc = context;
    (void)uc;
#if defined(__APPLE__) && defined(__aarch64__)
    if (uc && uc->uc_mcontext) {
        c.pc = uc->uc_mcontext->__ss.__pc;
        c.lr = uc->uc_mcontext->__ss.__lr;
        c.sp = uc->uc_mcontext->__ss.__sp;
    }
#elif defined(__APPLE__) && defined(__x86_64__)
    if (uc && uc->uc_mcontext) {
        c.pc = uc->uc_mcontext->__ss.__rip;
        c.sp = uc->uc_mcontext->__ss.__rsp;
    }
#elif defined(__linux__) && defined(__x86_64__)
    if (uc) {
        c.pc = (uint64_t)uc->uc_mcontext.gregs[REG_RIP];
        c.sp = (uint64_t)uc->uc_mcontext.gregs[REG_RSP];
    }
#elif defined(__linux__) && defined(__aarch64__)
    if (uc) {
        c.pc = uc->uc_mcontext.pc;
        c.lr = uc->uc_mcontext.regs[30];
        c.sp = uc->uc_mcontext.sp;
    }
#endif
    c.frames = frames;
    if (reporter) {
        c.frameCount = backtrace(frames, MAX_FRAMES);
        writeReport(&c, STDERR_FILENO);
        finishReport();
    }

    int useDefault = 1;
    if (slot < FATAL_COUNT) {
        struct sigaction next = s_Previous[slot];
        if (next.sa_flags & SA_SIGINFO) useDefault = 0;
        else if (next.sa_handler == SIG_IGN) next.sa_handler = SIG_DFL;
        else if (next.sa_handler != SIG_DFL) useDefault = 0;
        sigaction(sig, &next, NULL);
    } else {
        signal(sig, SIG_DFL);
    }
    int sent = useDefault || !info || sig == SIGABRT || info->si_code == SI_USER || info->si_code <= 0;
#ifdef SI_QUEUE
    if (info && info->si_code == SI_QUEUE) sent = 1;
#endif
    s_InHandler = 0;
    if (sent) {
        raise(sig);
    }
}

static void describeSystem(void)
{
    struct utsname u;
    if (uname(&u) == 0) {
        snprintf(s_OsLine, sizeof(s_OsLine), "%s %s on %s", u.sysname, u.release, u.machine);
    }
    Dl_info image;
    if (dladdr((void *)&ffxCrashInstall, &image) && image.dli_fname) {
        snprintf(s_ImageLine, sizeof(s_ImageLine), "%s loaded at %p", image.dli_fname, image.dli_fbase);
    }
}

void ffxCrashInstall(const char *text)
{
    if (text && *text) {
        copyText(s_Version, sizeof(s_Version), text);
    }
    if (s_Installed) {
        return;
    }
    s_Installed = 1;
    describeSystem();
    void *warm[4];
    backtrace(warm, 4);
    stack_t current;
    if (sigaltstack(NULL, &current) != 0 || (current.ss_flags & SS_DISABLE) || current.ss_size < sizeof(s_AltStack)) {
        stack_t ours = { .ss_sp = s_AltStack, .ss_size = sizeof(s_AltStack), .ss_flags = 0 };
        sigaltstack(&ours, NULL);
    }
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = crashHandler;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigemptyset(&sa.sa_mask);
    for (int i = 0; i < FATAL_COUNT; i++) {
        sigaction(s_FatalSignals[i], &sa, &s_Previous[i]);
    }
}

#else
/* ---- Windows ---- */
static void sleepBriefly(void) { Sleep(10); }

static void putCode(Sink s, void *address)
{
    putx(s, (uint64_t)(uintptr_t)address);
    HMODULE module = NULL;
    wchar_t wide[MAX_PATH];
    char name[MAX_PATH * 3];
    if (address && GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                      (LPCWSTR)address, &module) && module) {
        DWORD n = GetModuleFileNameW(module, wide, MAX_PATH);
        if (n && n < MAX_PATH) {
            wchar_t *base = wide;
            for (wchar_t *p = wide; *p; p++) {
                if (*p == L'\\' || *p == L'/') base = p + 1;
            }
            if (WideCharToMultiByte(CP_UTF8, 0, base, -1, name, sizeof(name), NULL, NULL)) {
                put(s, "  "); put(s, name); put(s, "+");
                putx(s, (uint64_t)((uintptr_t)address - (uintptr_t)module));
            }
        }
    }
    put(s, "\n");
}

static void putFrames(Sink s, const CrashInfo *c)
{
    put(s, "\nBacktrace (");
    putd(s, c->frameCount);
    put(s, " frames, innermost first; module+offset):\n");
    for (int i = 0; i < c->frameCount; i++) {
        put(s, "  #"); putd(s, i); put(s, " "); putCode(s, c->frames[i]);
    }
}

static Sink errSink(void)
{
    intptr_t h = _get_osfhandle(2);
    return h == -1 || h == -2 ? NO_SINK : (HANDLE)h;
}

static int walkStack(const CONTEXT *from, void **frames, int max)
{
    int n = 0;
#if defined(_M_X64) || defined(__x86_64__)
    CONTEXT ctx = *from;
    const NT_TIB *tib = (const NT_TIB *)NtCurrentTeb();
    const DWORD64 low = (DWORD64)(uintptr_t)tib->StackLimit, high = (DWORD64)(uintptr_t)tib->StackBase;
    while (n < max && ctx.Rip) {
        frames[n++] = (void *)(uintptr_t)ctx.Rip;
        DWORD64 base = 0;
        PRUNTIME_FUNCTION fn = RtlLookupFunctionEntry(ctx.Rip, &base, NULL);
        if (!fn) {
            if (ctx.Rsp < low || ctx.Rsp > high - 8) break;
            ctx.Rip = *(DWORD64 *)(uintptr_t)ctx.Rsp;
            ctx.Rsp += 8;
            continue;
        }
        void *handlerData = NULL;
        DWORD64 establisher = 0;
        RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, ctx.Rip, fn, &ctx, &handlerData, &establisher, NULL);
    }
#else
    (void)from;
    n = CaptureStackBackTrace(0, (DWORD)max, frames, NULL);
#endif
    return n;
}

static void reportWindows(const char *what, uint64_t code, const char *detail, int hasAddress, uint64_t address,
                          EXCEPTION_POINTERS *ep)
{
    static void *frames[MAX_FRAMES];
    CrashInfo c = { 0 };
    c.what = what; c.code = code; c.detail = detail; c.hasAddress = hasAddress; c.address = address;
    c.frames = frames;
    if (ep && ep->ContextRecord) {
#if defined(_M_X64) || defined(__x86_64__)
        c.pc = ep->ContextRecord->Rip; c.sp = ep->ContextRecord->Rsp;
#elif defined(_M_ARM64) || defined(__aarch64__)
        c.pc = ep->ContextRecord->Pc; c.lr = ep->ContextRecord->Lr; c.sp = ep->ContextRecord->Sp;
#endif
        c.frameCount = walkStack(ep->ContextRecord, frames, MAX_FRAMES);
    } else {
        c.frameCount = CaptureStackBackTrace(0, MAX_FRAMES, frames, NULL);
    }
    writeReport(&c, errSink());
    if (s_MiniDumpWriteDump && s_DumpPathW[0]) {
        HANDLE dump = CreateFileW(s_DumpPathW, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (dump != INVALID_HANDLE_VALUE) {
            struct { DWORD ThreadId; EXCEPTION_POINTERS *ExceptionPointers; BOOL ClientPointers; } info = {
                GetCurrentThreadId(), ep, FALSE
            };
            s_MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), dump, 0x00000000 | 0x00000040 | 0x00001000,
                                ep ? &info : NULL, NULL, NULL);
            CloseHandle(dump);
        }
    }
}

static const char *exceptionName(DWORD code)
{
    switch (code) {
    case EXCEPTION_ACCESS_VIOLATION:     return "EXCEPTION_ACCESS_VIOLATION";
    case EXCEPTION_STACK_OVERFLOW:       return "EXCEPTION_STACK_OVERFLOW";
    case EXCEPTION_ILLEGAL_INSTRUCTION:  return "EXCEPTION_ILLEGAL_INSTRUCTION";
    case EXCEPTION_INT_DIVIDE_BY_ZERO:   return "EXCEPTION_INT_DIVIDE_BY_ZERO";
    case EXCEPTION_DATATYPE_MISALIGNMENT:return "EXCEPTION_DATATYPE_MISALIGNMENT";
    case EXCEPTION_IN_PAGE_ERROR:        return "EXCEPTION_IN_PAGE_ERROR";
    case EXCEPTION_PRIV_INSTRUCTION:     return "EXCEPTION_PRIV_INSTRUCTION";
    case EXCEPTION_BREAKPOINT:           return "EXCEPTION_BREAKPOINT";
    case 0xC0000409:                     return "STATUS_STACK_BUFFER_OVERRUN (fail fast)";
    default:                             return "exception";
    }
}

static LONG WINAPI exceptionFilter(EXCEPTION_POINTERS *ep)
{
    if (s_InHandler) return EXCEPTION_CONTINUE_SEARCH;
    s_InHandler = 1;
    const int reporter = claimReport();
    if (!reporter) awaitReport();
    static char what[96];
    DWORD code = ep && ep->ExceptionRecord ? ep->ExceptionRecord->ExceptionCode : 0;
    const char *name = exceptionName(code);
    char *w = what;
    while (*name && w < what + 60) *w++ = *name++;
    const char *sep = " 0x";
    while (*sep) *w++ = *sep++;
    for (int i = 7; i >= 0; i--) *w++ = "0123456789abcdef"[(code >> (4 * i)) & 15];
    *w = 0;
    const char *detail = NULL;
    int hasAddress = 0;
    uint64_t address = 0;
    if (ep && ep->ExceptionRecord) {
        address = (uint64_t)(uintptr_t)ep->ExceptionRecord->ExceptionAddress;
        hasAddress = 1;
        if ((code == EXCEPTION_ACCESS_VIOLATION || code == EXCEPTION_IN_PAGE_ERROR) &&
            ep->ExceptionRecord->NumberParameters >= 2) {
            ULONG_PTR kind = ep->ExceptionRecord->ExceptionInformation[0];
            detail = kind == 0 ? "read" : kind == 1 ? "write" : kind == 8 ? "execute (DEP)" : "access";
            address = ep->ExceptionRecord->ExceptionInformation[1];
        }
    }
    if (reporter) {
        reportWindows(what, code, detail, hasAddress, address, ep);
        finishReport();
    }
    s_InHandler = 0;
    return s_PreviousFilter ? s_PreviousFilter(ep) : EXCEPTION_CONTINUE_SEARCH;
}

static void abortHandler(int sig)
{
    (void)sig;
    if (s_InHandler) return;
    s_InHandler = 1;
    if (claimReport()) {
        reportWindows("SIGABRT (abort)", SIGABRT, NULL, 0, 0, NULL);
        finishReport();
    } else {
        awaitReport();
    }
    s_InHandler = 0;
}

#if defined(_MSC_VER) || defined(_UCRT)
static void invalidParameter(const wchar_t *expression, const wchar_t *function, const wchar_t *file,
                             unsigned int line, uintptr_t reserved)
{
    (void)expression; (void)function; (void)file; (void)line; (void)reserved;
    if (s_InHandler) return;
    s_InHandler = 1;
    if (claimReport()) {
        reportWindows("invalid parameter passed to a C runtime function", 0, NULL, 0, 0, NULL);
    } else {
        awaitReport();
    }
    TerminateProcess(GetCurrentProcess(), 0xC000000D);
}
#endif

static void describeSystem(void)
{
    typedef LONG(WINAPI *RtlGetVersionFn)(OSVERSIONINFOW *);
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    RtlGetVersionFn getVersion = ntdll ? (RtlGetVersionFn)(void *)GetProcAddress(ntdll, "RtlGetVersion") : NULL;
    OSVERSIONINFOW v;
    memset(&v, 0, sizeof(v));
    v.dwOSVersionInfoSize = sizeof(v);
    if (getVersion && getVersion(&v) == 0) {
        snprintf(s_OsLine, sizeof(s_OsLine), "Windows %lu.%lu build %lu", (unsigned long)v.dwMajorVersion,
                 (unsigned long)v.dwMinorVersion, (unsigned long)v.dwBuildNumber);
    } else {
        snprintf(s_OsLine, sizeof(s_OsLine), "Windows");
    }
    HMODULE self = NULL;
    wchar_t wide[MAX_PATH];
    char name[MAX_PATH * 3];
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCWSTR)(void *)&ffxCrashInstall, &self) &&
        GetModuleFileNameW(self, wide, MAX_PATH) &&
        WideCharToMultiByte(CP_UTF8, 0, wide, -1, name, sizeof(name), NULL, NULL)) {
        snprintf(s_ImageLine, sizeof(s_ImageLine), "%s loaded at %p", name, (void *)self);
    }
}

void ffxCrashInstall(const char *text)
{
    if (text && *text) {
        copyText(s_Version, sizeof(s_Version), text);
    }
    if (s_Installed) {
        return;
    }
    s_Installed = 1;
    describeSystem();
    HMODULE dbghelp = LoadLibraryW(L"dbghelp.dll");
    if (dbghelp) {
        s_MiniDumpWriteDump = (MiniDumpWriteDumpFn)(void *)GetProcAddress(dbghelp, "MiniDumpWriteDump");
    }
    ULONG guarantee = 64 * 1024;
    SetThreadStackGuarantee(&guarantee);
    s_PreviousFilter = SetUnhandledExceptionFilter(exceptionFilter);
    signal(SIGABRT, abortHandler);
#if defined(_MSC_VER) || defined(_UCRT)
    _set_invalid_parameter_handler(invalidParameter);
#endif
}
#endif

/* ---- deliberate crashes for automated tests ---- */
static volatile int s_CrashSink;
#if defined(__clang__)
__attribute__((optnone))
#elif defined(__GNUC__)
__attribute__((optimize("O0")))
#endif
static int overflowStack(volatile int depth)
{
    volatile char pad[4096];
    pad[0] = (char)depth;
    pad[sizeof(pad) - 1] = (char)depth;
    if (s_CrashSink < 0) return 0;
    return overflowStack(depth + 1) + pad[0] + pad[sizeof(pad) - 1];
}

#if defined(__GNUC__) || defined(__clang__)
__attribute__((no_sanitize("undefined")))
#endif
static void writeNowhere(void)
{
    volatile int *volatile nowhere = NULL;
    *nowhere = 1;
}

void ffxCrashTestTrigger(void)
{
    const char *mode = getenv("FFX_TEST_CRASH");
    if (!mode || !*mode) {
        return;
    }
    fprintf(stderr, "[crash] FFX_TEST_CRASH=%s: crashing on purpose\n", mode);
    fflush(stderr);
    if (!strcmp(mode, "segv")) {
        writeNowhere();
    } else if (!strcmp(mode, "abort")) {
        abort();
    } else if (!strcmp(mode, "stack")) {
        s_CrashSink = overflowStack(0);
    } else if (!strcmp(mode, "fpe")) {
#ifdef _WIN32
        RaiseException(EXCEPTION_INT_DIVIDE_BY_ZERO, 0, 0, NULL);
#else
        raise(SIGFPE);
#endif
    } else if (!strcmp(mode, "ill")) {
#if defined(__GNUC__) || defined(__clang__)
        __builtin_trap();
#else
        abort();
#endif
    } else {
        fprintf(stderr, "[crash] unknown FFX_TEST_CRASH mode (segv, abort, stack, fpe, ill)\n");
    }
}
