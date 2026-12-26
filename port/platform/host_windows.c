/* Operating system functions for Windows. */
#include "host.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct HostCoro {
    void *fiber;
    void (*body)(void *);
    void *arg;
};

enum { STACK_BYTES = 4 << 20 };

/* The main stack and fiber stacks can lie in the low 4 GiB, in the range of EE words. */
int hostOnStack(const void *pointer)
{
    const NT_TIB *tib = (const NT_TIB *)NtCurrentTeb();
    ULONG_PTR p = (ULONG_PTR)pointer;

    return p >= (ULONG_PTR)tib->StackLimit && p < (ULONG_PTR)tib->StackBase;
}

static HostCoro *s_Current, *s_Finished;

static void collect(void)
{
    if (s_Finished) {      /* a fiber cannot delete itself */
        hostCoroDestroy(s_Finished);
        s_Finished = 0;
    }
}

static HostCoro *allocate(void)
{
    HostCoro *coro = calloc(1, sizeof(*coro));

    if (!coro) {
        abort();
    }
    return coro;
}

static void WINAPI start(void *self)
{
    HostCoro *coro = self;

    collect();
    coro->body(coro->arg);
    fprintf(stderr, "ffx: a coroutine returned\n");
    abort();
}

HostCoro *hostCoroSelf(void)
{
    if (!s_Current) {
        s_Current = allocate();
        s_Current->fiber = ConvertThreadToFiber(0);
    }
    return s_Current;
}

HostCoro *hostCoroCreate(void (*body)(void *), void *arg)
{
    HostCoro *coro = allocate();

    hostCoroSelf();
    coro->body = body;
    coro->arg = arg;
    coro->fiber = CreateFiber(STACK_BYTES, start, coro);
    if (!coro->fiber) {
        fprintf(stderr, "ffx: cannot create a fiber\n");
        abort();
    }
    return coro;
}

void hostCoroSwitch(HostCoro *to)
{
    if (to != hostCoroSelf()) {
        s_Current = to;
        SwitchToFiber(to->fiber);
        collect();
    }
}

void hostCoroFinish(HostCoro *to)
{
    s_Finished = hostCoroSelf();
    s_Current = to;
    SwitchToFiber(to->fiber);
}

void hostCoroDestroy(HostCoro *coro)
{
    DeleteFiber(coro->fiber);
    free(coro);
}

static DWORD WINAPI watchdog(void *fn)
{
    for (;;) {
        Sleep(1000);
        (*(void (**)(void))fn)();
    }
    return 0;
}

void hostStartWatchdog(void (*fn)(void))
{
    static void (*s_Fn)(void);
    HANDLE thread;

    s_Fn = fn;
    thread = CreateThread(0, 0, watchdog, &s_Fn, 0, 0);
    if (thread) {
        CloseHandle(thread);
    }
}

static void (*s_Crashed)(void);

static LONG WINAPI crash(EXCEPTION_POINTERS *e)
{
    s_Crashed();
    fprintf(stderr, "exception %08lX at %p\n", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress);
#if defined(__x86_64__)
    /* Unwind from the faulting instruction rather than from the exception filter. */
    CONTEXT context = *e->ContextRecord;
    for (int i = 0; i < 32 && context.Rip; i++) {
        DWORD64 base, frame;
        void *data;
        RUNTIME_FUNCTION *fn = RtlLookupFunctionEntry(context.Rip, &base, NULL);

        fprintf(stderr, "%d   %p\n", i, (void *)context.Rip);
        if (fn) {
            RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, context.Rip, fn, &context, &data, &frame, NULL);
        } else {
            context.Rip = *(DWORD64 *)context.Rsp;
            context.Rsp += sizeof(DWORD64);
        }
    }
#endif
    return EXCEPTION_CONTINUE_SEARCH;
}

void hostCatchCrashes(void (*fn)(void))
{
    s_Crashed = fn;
    SetUnhandledExceptionFilter(crash);
}

int hostIsDirectory(const char *path)
{
    DWORD attributes = GetFileAttributesA(path);

    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

int hostMakeDirectory(const char *path)
{
    return CreateDirectoryA(path, 0) || hostIsDirectory(path) ? 0 : -1;
}

int hostRemove(const char *path)
{
    return (hostIsDirectory(path) ? RemoveDirectoryA(path) : DeleteFileA(path)) ? 0 : -1;
}

/* NTFS returns the names in ascending order */
int hostListDirectory(const char *path, void (*entry)(void *context, const char *name), void *context)
{
    char pattern[1024];
    WIN32_FIND_DATAA found;
    HANDLE search;

    snprintf(pattern, sizeof(pattern), "%s\\*", path);
    search = FindFirstFileA(pattern, &found);
    if (search == INVALID_HANDLE_VALUE) {
        return -1;
    }
    do {
        if (strcmp(found.cFileName, ".") != 0 && strcmp(found.cFileName, "..") != 0) {
            entry(context, found.cFileName);
        }
    } while (FindNextFileA(search, &found));
    FindClose(search);
    return 0;
}
