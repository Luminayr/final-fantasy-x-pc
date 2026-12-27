/* Operating system functions for macOS and Linux. */
#include "host.h"
#include <dirent.h>
#include <execinfo.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* A coroutine is a thread that waits until it is told to run. Slower than swapping stacks by hand, but portable, and
 * debuggers and sanitizers understand it. */
struct HostCoro {
    pthread_cond_t wake;
    void (*body)(void *);
    void *arg;
    int run, kill;
};

enum { STACK_BYTES = 4 << 20 };

static pthread_mutex_t s_Lock = PTHREAD_MUTEX_INITIALIZER;      /* held by the coroutine that runs */
static HostCoro *s_Current;

static void leave(HostCoro *self)
{
    pthread_cond_destroy(&self->wake);
    free(self);
    pthread_mutex_unlock(&s_Lock);
    pthread_exit(0);
}

static void waitForTurn(HostCoro *self)
{
    while (!self->run) {
        pthread_cond_wait(&self->wake, &s_Lock);
    }
    self->run = 0;
    if (self->kill) {
        leave(self);
    }
    s_Current = self;
}

static HostCoro *allocate(void)
{
    HostCoro *coro = calloc(1, sizeof(*coro));

    if (!coro || pthread_cond_init(&coro->wake, 0) != 0) {
        abort();
    }
    return coro;
}

static void *start(void *self)
{
    HostCoro *coro = self;

    pthread_mutex_lock(&s_Lock);
    waitForTurn(coro);
    coro->body(coro->arg);
    fprintf(stderr, "ffx: a coroutine returned\n");
    abort();
}

HostCoro *hostCoroSelf(void)
{
    if (!s_Current) {
        pthread_mutex_lock(&s_Lock);
        s_Current = allocate();
    }
    return s_Current;
}

HostCoro *hostCoroCreate(void (*body)(void *), void *arg)
{
    HostCoro *coro = allocate();
    pthread_attr_t attr;
    pthread_t thread;

    hostCoroSelf();
    coro->body = body;
    coro->arg = arg;
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, STACK_BYTES);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    if (pthread_create(&thread, &attr, start, coro) != 0) {
        fprintf(stderr, "ffx: cannot create a thread\n");
        abort();
    }
    pthread_attr_destroy(&attr);
    return coro;
}

static void wake(HostCoro *coro)
{
    coro->run = 1;
    pthread_cond_signal(&coro->wake);
}

void hostCoroSwitch(HostCoro *to)
{
    HostCoro *self = hostCoroSelf();

    if (to != self) {
        wake(to);
        waitForTurn(self);
    }
}

void hostCoroFinish(HostCoro *to)
{
    HostCoro *self = hostCoroSelf();

    wake(to);
    leave(self);
}

void hostCoroDestroy(HostCoro *coro)
{
    coro->kill = 1;
    wake(coro);
}

static void *watchdog(void *fn)
{
    for (;;) {
        sleep(1);
        (*(void (**)(void))fn)();
    }
    return 0;
}

void hostStartWatchdog(void (*fn)(void))
{
    static void (*s_Fn)(void);
    pthread_t thread;

    s_Fn = fn;
    if (pthread_create(&thread, 0, watchdog, &s_Fn) == 0) {
        pthread_detach(thread);
    }
}

static void (*s_Crashed)(void);

static void crash(int number)
{
    void *frames[48];

    signal(number, SIG_DFL);
    s_Crashed();
    backtrace_symbols_fd(frames, backtrace(frames, 48), STDERR_FILENO);
    if (number == SIGABRT) {
        raise(number);
    }      /* otherwise the instruction runs again, now with the default action: the system's report shows it */
}

void hostCatchCrashes(void (*fn)(void))
{
    static const int numbers[] = { SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT, SIGTRAP };
    struct sigaction action, old;
    unsigned i;

    s_Crashed = fn;
    memset(&action, 0, sizeof(action));
    action.sa_handler = crash;
    action.sa_flags = SA_NODEFER;
    for (i = 0; i < sizeof(numbers) / sizeof(*numbers); i++) {
        if (sigaction(numbers[i], 0, &old) == 0 && old.sa_handler == SIG_DFL) {      /* a sanitizer keeps its own */
            sigaction(numbers[i], &action, 0);
        }
    }
}

int hostIsDirectory(const char *path)
{
    struct stat st;

    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

int hostMakeDirectory(const char *path)
{
    return mkdir(path, 0777) == 0 || hostIsDirectory(path) ? 0 : -1;
}

int hostRemove(const char *path)
{
    return remove(path);
}

static int compareNames(const void *a, const void *b)
{
    return strcmp(*(char *const *)a, *(char *const *)b);
}

int hostListDirectory(const char *path, void (*entry)(void *context, const char *name), void *context)
{
    DIR *dir = opendir(path);
    struct dirent *d;
    char **names = 0;
    size_t count = 0, i;

    if (!dir) {
        return -1;
    }
    while ((d = readdir(dir)) != 0) {
        if (strcmp(d->d_name, ".") != 0 && strcmp(d->d_name, "..") != 0) {
            names = realloc(names, (count + 1) * sizeof(*names));
            if (!names || !(names[count++] = strdup(d->d_name))) {
                abort();
            }
        }
    }
    closedir(dir);
    if (count) {
        qsort(names, count, sizeof(*names), compareNames);
    }
    for (i = 0; i < count; i++) {
        entry(context, names[i]);
        free(names[i]);
    }
    free(names);
    return 0;
}
