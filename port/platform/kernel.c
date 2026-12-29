/* Threads, semaphores and interrupts of the EE kernel, and the coroutines of the game's own task system.
 * Everything runs on one host thread at a time, and time passes only here: see "Threads and time" in docs/PLATFORM.md. */
#include "platform.h"
#include "atel_dbg.h"
#include "host.h"
#include "ffx/host_hooks.h"
#include <string.h>

enum { MAX_THREADS = 64, MAX_SEMAS = 128, MAX_HANDLERS = 16, MAX_TASKS = 256, VSYNC_CAUSE = 2 };
enum { POLLS_PER_VSYNC = 4096 };      /* a loop that polls this often without a vertical blank gets one */

typedef enum { UNUSED, DORMANT, READY, RUNNING, WAITING } State;

typedef struct Thread {
    State state;
    int priority, initPriority, sema;
    u32 order;                 /* of becoming ready or beginning to wait: first come, first served */
    void (*entry)(void *);
    void *arg;
    HostCoro *coro;            /* what to continue: the thread's own stack or that of the task that it was running */
    HostCoro *own;
    u32 option;
} Thread;

typedef struct Sema {
    int used, count, max, init, option;
} Sema;

typedef struct Handler {
    int id, cause;
    void (*fn)(void);
} Handler;

typedef struct HostTask {
    SaTask *slot;
    HostCoro *coro, *resumer;
} HostTask;

static Thread s_Threads[MAX_THREADS] = { { UNUSED }, { .state = RUNNING, .priority = 1, .initPriority = 1 } };
static Thread *s_Current = &s_Threads[1];
static Sema s_Semas[MAX_SEMAS];
static Handler s_Handlers[MAX_HANDLERS];
static HostTask s_Tasks[MAX_TASKS];
static u32 s_CauseMask, s_Order, s_Polls;
static int s_InInterrupt, s_NextHandler;
unsigned int ffxVsyncCount;

/* ---- time ---- */

static void runVsync(void)
{
    int i;

    ffxVsyncCount++;
    s_Polls = 0;
    s_InInterrupt = 1;
    ffxHardwareVsync();
    ffxPadVsync();
    ffxSifVsync();
    ffxCdVsync();
    for (i = 0; i < MAX_HANDLERS; i++) {
        if (s_Handlers[i].fn && s_Handlers[i].cause == VSYNC_CAUSE && (s_CauseMask >> VSYNC_CAUSE & 1)) {
            s_Handlers[i].fn();
        }
    }
    s_InInterrupt = 0;
    ffxWatchGame();
    ffxAtelDbgVsync();
    ffxEffectTest();
    if (ffxOptions.vsyncs && ffxVsyncCount >= ffxOptions.vsyncs) {
        ffxStop("the requested number of vertical blanks");
    }
}

int ffxInInterrupt(void)
{
    return s_InInterrupt;
}

/* ---- scheduling ---- */

static Thread *best(void)
{
    Thread *t, *found = 0;

    for (t = s_Threads + 1; t < s_Threads + MAX_THREADS; t++) {
        if (t->state == READY && (!found || t->priority < found->priority ||
                                  (t->priority == found->priority && (s32)(t->order - found->order) < 0))) {
            found = t;
        }
    }
    return found;
}

static void setReady(Thread *t)
{
    t->state = READY;
    t->order = s_Order++;
}

static void threadBody(void *self)
{
    Thread *t = self;

    t->entry(t->arg);
    t->state = DORMANT;      /* ExitThread */
    t->own = t->coro = 0;
    while (!(t = best())) {
        runVsync();
    }
    t->state = RUNNING;
    s_Current = t;
    if (!t->coro) {
        t->own = t->coro = hostCoroCreate(threadBody, t);
    }
    hostCoroFinish(t->coro);
}

/* The running thread is ready or waits. Continue the best one; if all wait, time passes until one does not. */
static void dispatch(void)
{
    Thread *self = s_Current, *next;

    while (!(next = best())) {
        runVsync();
    }
    next->state = RUNNING;
    if (next == self) {
        return;
    }
    s_Current = next;
    self->coro = hostCoroSelf();
    if (!next->coro) {
        next->own = next->coro = hostCoroCreate(threadBody, next);
    }
    hostCoroSwitch(next->coro);
}

/* Give way to a thread with a higher priority that has become ready. */
static void reschedule(void)
{
    Thread *t;

    if (s_InInterrupt || s_Current->state != RUNNING) {
        return;
    }
    t = best();
    if (t && t->priority < s_Current->priority) {
        s_Current->state = READY;      /* it keeps its place in front of the others with this priority */
        dispatch();
    }
}

void ffxWaitVsync(void)
{
    if (s_InInterrupt) {
        ffxFatal("an interrupt handler waits for a vertical blank");
    }
    runVsync();
    reschedule();
}

void ffxIdle(void)
{
    ffxWaitVsync();
}

void ffxPoll(void)
{
    if (!s_InInterrupt && ++s_Polls >= POLLS_PER_VSYNC) {
        ffxWaitVsync();
    }
}

void ffxKernelDump(void)
{
    static const char *const names[] = { "unused", "dormant", "ready", "running", "waiting" };
    int i;

    for (i = 1; i < MAX_THREADS; i++) {
        const Thread *t = &s_Threads[i];

        if (t->state != UNUSED) {
            ffxLog("thread %d: %s, priority %d, semaphore %d", i, names[t->state], t->priority, t->state == WAITING ? t->sema : 0);
        }
    }
}

/* ---- threads ---- */

static Thread *thread(s32 tid)
{
    return tid > 0 && tid < MAX_THREADS && s_Threads[tid].state != UNUSED ? &s_Threads[tid] : 0;
}

s32 CreateThread(ThreadParam *p)
{
    int i;

    for (i = 2; i < MAX_THREADS; i++) {
        if (s_Threads[i].state == UNUSED) {
            Thread *t = &s_Threads[i];

            memset(t, 0, sizeof(*t));
            t->state = DORMANT;
            t->entry = p->entry;
            t->priority = t->initPriority = p->initPriority;
            t->option = p->option;
            return i;
        }
    }
    ffxFatal("too many threads");
}

void StartThread(s32 tid, void *arg)
{
    Thread *t = thread(tid);

    if (t && t->state == DORMANT) {
        t->arg = arg;
        t->priority = t->initPriority;
        setReady(t);
        reschedule();
    }
}

void TerminateThread(s32 tid)
{
    Thread *t = thread(tid);

    if (t && t != s_Current && t->state != DORMANT) {
        if (t->coro && t->coro != t->own) {
            ffxLog("thread %d is terminated inside a task", tid);
        }
        if (t->own) {
            hostCoroDestroy(t->own);
        }
        t->own = t->coro = 0;
        t->state = DORMANT;
    }
}

void DeleteThread(s32 tid)
{
    Thread *t = thread(tid);

    if (t && t->state == DORMANT) {
        t->state = UNUSED;
    }
}

void ChangeThreadPriority(s32 tid, s32 priority)
{
    Thread *t = tid ? thread(tid) : s_Current;

    if (t) {
        t->priority = priority;
        reschedule();
    }
}

s32 GetThreadId(void)
{
    return (s32)(s_Current - s_Threads);
}

s32 ReferThreadStatus(s32 tid, ThreadParam *p)
{
    static const u8 status[] = { 0, 0x10, 2, 1, 4 };      /* THS_DORMANT, READY, RUN, WAIT */
    Thread *t = tid ? thread(tid) : s_Current;

    if (!t) {
        return -1;
    }
    if (p) {
        memset(p, 0, sizeof(*p));
        p->status = status[t->state];
        p->entry = t->entry;
        p->initPriority = t->initPriority;
        p->currentPriority = t->priority;
        p->option = t->option;
        p->waitType = t->state == WAITING ? 2 : 0;
        p->waitId = t->state == WAITING ? t->sema : 0;
    }
    return status[t->state];
}

/* ---- semaphores ---- */

static Sema *sema(s32 id)
{
    return id > 0 && id < MAX_SEMAS && s_Semas[id].used ? &s_Semas[id] : 0;
}

static Thread *waiter(s32 id)
{
    Thread *t, *found = 0;

    for (t = s_Threads + 1; t < s_Threads + MAX_THREADS; t++) {
        if (t->state == WAITING && t->sema == id && (!found || (s32)(t->order - found->order) < 0)) {
            found = t;
        }
    }
    return found;
}

s32 CreateSema(SemaParam *p)
{
    int i;

    for (i = 1; i < MAX_SEMAS; i++) {
        if (!s_Semas[i].used) {
            s_Semas[i] = (Sema){ 1, p->initCount, p->maxCount, p->initCount, p->option };
            return i;
        }
    }
    ffxFatal("too many semaphores");
}

s32 DeleteSema(s32 id)
{
    Sema *s = sema(id);
    Thread *t;

    if (!s) {
        return -1;
    }
    s->used = 0;
    while ((t = waiter(id)) != 0) {
        setReady(t);
    }
    reschedule();
    return id;
}

s32 iSignalSema(s32 id)
{
    Sema *s = sema(id);
    Thread *t;

    if (!s) {
        return -1;
    }
    if ((t = waiter(id)) != 0) {
        setReady(t);
    } else if (s->count < s->max) {
        s->count++;
    }
    return id;
}

s32 SignalSema(s32 id)
{
    s32 result = iSignalSema(id);

    reschedule();
    return result;
}

s32 WaitSema(s32 id)
{
    Sema *s = sema(id);

    if (!s) {
        ffxLog("WaitSema(%d): no such semaphore", id);
        return -1;
    }
    if (s_InInterrupt) {
        ffxFatal("an interrupt handler waits for semaphore %d", id);
    }
    if (s->count > 0) {
        s->count--;
        return id;
    }
    s_Current->state = WAITING;
    s_Current->sema = id;
    s_Current->order = s_Order++;
    dispatch();
    return id;
}

s32 ReferSemaStatus(s32 id, SemaParam *p)
{
    Sema *s = sema(id);
    Thread *t;

    if (!s) {
        return -1;
    }
    memset(p, 0, sizeof(*p));
    p->currentCount = s->count;
    p->maxCount = s->max;
    p->initCount = s->init;
    p->option = s->option;
    for (t = s_Threads + 1; t < s_Threads + MAX_THREADS; t++) {
        p->numWaitThreads += t->state == WAITING && t->sema == id;
    }
    return id;
}

/* ---- interrupts ---- */

int AddIntcHandler(int cause, void (*fn)(void), int next)
{
    int i;

    (void)next;
    for (i = 0; i < MAX_HANDLERS; i++) {
        if (!s_Handlers[i].fn) {
            s_Handlers[i] = (Handler){ ++s_NextHandler, cause, fn };
            return s_NextHandler;
        }
    }
    ffxFatal("too many interrupt handlers");
}

void RemoveIntcHandler(int cause, int id)
{
    int i;

    for (i = 0; i < MAX_HANDLERS; i++) {
        if (s_Handlers[i].fn && s_Handlers[i].cause == cause && s_Handlers[i].id == id) {
            s_Handlers[i].fn = 0;
        }
    }
}

int EnableIntc(int cause)
{
    int old = s_CauseMask >> cause & 1;

    s_CauseMask |= 1u << cause;
    return !old;
}

int DisableIntc(int cause)
{
    int old = s_CauseMask >> cause & 1;

    s_CauseMask &= ~(1u << cause);
    return old;
}

/* ---- the game's cooperative tasks, see include/ffx/host_hooks.h ---- */

static HostTask *findTask(SaTask *slot)
{
    int i;

    for (i = 0; i < MAX_TASKS; i++) {
        if (s_Tasks[i].slot == slot) {
            return &s_Tasks[i];
        }
    }
    return 0;
}

static void taskBody(void *self)
{
    HostTask *task = self;
    HostCoro *resumer;

    saTaskBody(task->slot);
    resumer = task->resumer;
    task->slot = 0;
    task->coro = 0;
    hostCoroFinish(resumer);
}

void saHostTaskStart(SaTask *slot)
{
    HostTask *task = findTask(slot);

    if (task) {
        hostCoroDestroy(task->coro);
    } else if (!(task = findTask(0))) {
        ffxFatal("too many tasks");
    }
    task->slot = slot;
    task->coro = hostCoroCreate(taskBody, task);
}

void saHostTaskResume(SaTask *slot)
{
    HostTask *task = findTask(slot);

    if (!task) {
        ffxFatal("a task is resumed that was not started");
    }
    task->resumer = hostCoroSelf();
    hostCoroSwitch(task->coro);
}

void saHostTaskYield(SaTask *slot)
{
    HostTask *task = findTask(slot);
    HostCoro *resumer;

    if (!task) {
        ffxFatal("a task yields that was not started");
    }
    resumer = task->resumer;
    task->coro = hostCoroSelf();
    hostCoroSwitch(resumer);
}

/* Switching interrupts off: they come only when a thread waits, see runVsync */
int DIntr(void)
{
    return 1;
}

int EIntr(void)
{
    return 1;
}

int LoadExecPS2(const char *path, int argc, char **argv)
{
    (void)path;
    (void)argc;
    (void)argv;
    return 0;
}
