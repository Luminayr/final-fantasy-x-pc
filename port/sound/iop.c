/* The IO processor, as far as sound needs it. The game's sound driver (IOPSOUND.IRX) and the sound library (LIBSD.IRX) are read
 * from the user's disc and interpreted, instruction by instruction. The kernel and the other libraries are C functions here:
 * the stubs through which a module calls them are replaced by an instruction that does not exist.
 *
 * Time passes in steps of one sample. In each step the interrupts come first, then the threads run until all wait, or until
 * their share of the instructions is used up. */
#include "iop.h"
#include "checksum.h"
#include "../platform/platform.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_THREADS = 32, MAX_OBJECTS = 32, MAX_IMPORTS = 160, MAX_SERVERS = 4, IRQS = 64 };
enum { UNUSED, DORMANT, READY, SLEEPING, DELAYED, ON_SEMA, ON_EVENT };
enum { V0 = 2, A0 = 4, A1, A2, A3, SP = 29, RA = 31 };
enum { IMPORT = 0x3F, END_OF_CALL = 0x1FFFF0, END_OF_THREAD = 0x1FFFF4, END_OF_SERVE = 0x1FFFF8, STACK_TOP = 0x1FF000 };
enum { SLICE = SAMPLE_CYCLES / 2, INTERRUPT_LIMIT = 20000000 };

typedef struct Cpu {
    u32 r[32], hi, lo, pc, next;
} Cpu;

typedef struct Thread {
    Cpu cpu;
    int state, priority, wakeups, object;
    u32 entry, stack, stackSize, order;
    u64 until;
    u32 bits, mode, result;                /* what it waits for in an event flag, and where the bits go */
    u32 returnTo, server;                  /* while it serves a remote procedure call */
} Thread;

typedef struct Object {                    /* a semaphore or an event flag */
    int used, isEvent;
    s32 count, max;
    u32 bits;
} Object;

typedef struct Import {
    char library[9];
    u32 ordinal;
    unsigned int calls;
} Import;

typedef struct Server {
    u32 id, function, buffer, queue, data;
    int state;                             /* 1: a call waits, 2: runs, 3: has ended */
    int command, size, receiveSize;
    void *receive;
    u32 answer;
} Server;

typedef struct Timer {
    int used, running;
    u32 period, handler, argument;
    u64 due;
} Timer;

_Alignas(16) u8 iopRam[IOP_RAM];
static u8 s_Io[0x10000];                   /* 0x1F800000: scratchpad and registers */
static Thread s_Threads[MAX_THREADS];
static Object s_Objects[MAX_OBJECTS];
static Import s_Imports[MAX_IMPORTS];
static Server s_Servers[MAX_SERVERS];
static Timer s_Timers[4];
static struct { u32 handler, argument; int enabled, pending; } s_Irqs[IRQS];
static u64 s_Time = IOP_CLOCK;             /* cycles; the driver takes 0 for "not yet" */
static u32 s_ImportCount, s_ServerCount, s_Order, s_Stack = STACK_TOP, s_Free = 0x10000, s_Exports, s_ExportCount;
static int s_InInterrupt, s_InterruptsOff, s_Switch, s_DelayedCount;
static u64 s_IrqPendingMask;
static Thread *s_Current;
static unsigned long long s_Instructions;

/* ---- memory ---- */

static void *memory(u32 address, u32 size)      /* 0 if it is not RAM */
{
    address &= 0x1FFFFFFF;
    u32 off = address & (IOP_RAM - 1);
    return address < 0x800000 && size <= IOP_RAM && off <= IOP_RAM - size ? iopRam + off : 0;
}

static void *ram(u32 address, u32 size)
{
    void *p = memory(address, size);

    if (!p) {
        ffxFatal("IO processor: 0x%X bytes at 0x%X are not memory", size, address);
    }
    return p;
}

static u32 get32(u32 address)
{
    u32 v;

    memcpy(&v, ram(address, 4), 4);
    return v;
}

static void put32(u32 address, u32 value)
{
    memcpy(ram(address, 4), &value, 4);
}

/* The DMA channels of the two cores; -1 for other registers. MADR, BCR, CHCR: 0, 4, 8 */
static int dmaCore(u32 io)
{
    return (io & ~15u) == 0x10C0 ? 0 : (io & ~15u) == 0x1500 ? 1 : -1;
}

static u32 ioRead(u32 address, u32 size)
{
    u32 a = address & 0x1FFFFFFF, value = 0;

    if (a >> 16 == 0x1F90) {
        value = spuRead(a & 0xFFFF);
        if (size == 4) {
            value |= (u32)spuRead((a + 2) & 0xFFFF) << 16;
        }
        return value;
    }
    if (a >> 16 != 0x1F80) {
        ffxFatal("IO processor: read of 0x%X at 0x%X", address, s_Current ? s_Current->cpu.pc : 0);
    }
    a &= 0xFFFF;
    if (size > sizeof(s_Io) || a > sizeof(s_Io) - size) {
        ffxFatal("IO processor: out-of-bounds I/O read of %u bytes at 0x%X", size, address);
    }
    if (dmaCore(a) >= 0 && (a & 12) == 0) {
        value = spuDmaAddress(dmaCore(a)) >> (a & 3) * 8;
    } else {
        memcpy(&value, s_Io + a, size);
        if (dmaCore(a) >= 0 && (a & 12) == 8 && size == 4) {
            value = (value & ~(1u << 24)) | (u32)spuDmaBusy(dmaCore(a)) << 24;
        }
    }
    return size == 4 ? value : value & ((1u << size * 8) - 1);
}

static void ioWrite(u32 address, u32 value, u32 size)
{
    u32 a = address & 0x1FFFFFFF;
    int core;

    if (a >> 16 == 0x1F90) {
        spuWrite(a & 0xFFFF, (u16)value);
        if (size == 4) {
            spuWrite((a + 2) & 0xFFFF, (u16)(value >> 16));
        }
        return;
    }
    if (a >> 16 != 0x1F80) {
        ffxFatal("IO processor: write to 0x%X at 0x%X", address, s_Current ? s_Current->cpu.pc : 0);
    }
    a &= 0xFFFF;
    if (size > sizeof(s_Io) || a > sizeof(s_Io) - size) {
        ffxFatal("IO processor: out-of-bounds I/O write of %u bytes at 0x%X", size, address);
    }
    memcpy(s_Io + a, &value, size);
    core = dmaCore(a);
    if (core >= 0 && (a & 15) == 8) {
        u32 madr, bcr;

        memcpy(&madr, s_Io + a - 8, 4);
        memcpy(&bcr, s_Io + a - 4, 4);
        if (value >> 24 & 1) {
            spuDmaStart(core, madr, (bcr & 0xFFFF) * (bcr >> 16) * 4, value & 1);
        } else {
            spuDmaStop(core);
        }
    }
}

static u32 load(u32 address, u32 size)
{
    const u8 *p = memory(address, size);
    u32 v = 0;

    if (!p) {
        return ioRead(address, size);
    }
    memcpy(&v, p, size);
    return v;
}

static void store(u32 address, u32 value, u32 size)
{
    u8 *p = memory(address, size);

    if (p) {
        memcpy(p, &value, size);
    } else {
        ioWrite(address, value, size);
    }
}

/* ---- threads ---- */

static void ready(Thread *t)
{
    t->state = READY;
    t->order = s_Order++;
    s_Switch = 1;
}

static u32 createThread(u32 entry, u32 stackSize, int priority)
{
    u32 i;

    for (i = 1; i < MAX_THREADS; i++) {
        Thread *t = &s_Threads[i];

        if (t->state == UNUSED) {
            memset(t, 0, sizeof(*t));
            s_Stack -= (stackSize + 15) & ~15u;
            t->state = DORMANT;
            t->entry = entry;
            t->stack = s_Stack;
            t->stackSize = stackSize;
            t->priority = priority;
            return i;
        }
    }
    ffxFatal("IO processor: too many threads");
}

static void begin(Cpu *c, u32 function, u32 a0, u32 a1, u32 stack, u32 end)
{
    c->pc = function;
    c->next = function + 4;
    c->r[A0] = a0;
    c->r[A1] = a1;
    c->r[SP] = stack - 32;
    c->r[RA] = end;
}

static void startThread(u32 id, u32 argument, u32 second)
{
    Thread *t = &s_Threads[id % MAX_THREADS];

    memset(&t->cpu, 0, sizeof(t->cpu));
    begin(&t->cpu, t->entry, argument, second, t->stack + t->stackSize, END_OF_THREAD);
    ready(t);
}

static void block(int state)
{
    if (s_InInterrupt || !s_Current) {
        ffxFatal("IO processor: an interrupt handler waits");
    }
    s_Current->state = state;
    s_InterruptsOff = 0;
    s_Switch = 1;
}

static u32 createObject(int isEvent, s32 count, s32 max, u32 bits)
{
    u32 i;

    for (i = 1; i < MAX_OBJECTS; i++) {
        if (!s_Objects[i].used) {
            s_Objects[i] = (Object){ 1, isEvent, count, max, bits };
            return i;
        }
    }
    ffxFatal("IO processor: too many semaphores");
}

static Object *object(u32 id, int isEvent)
{
    Object *o = &s_Objects[id % MAX_OBJECTS];

    if (id >= MAX_OBJECTS || !o->used || o->isEvent != isEvent) {
        ffxFatal("IO processor: %u is no %s", id, isEvent ? "event flag" : "semaphore");
    }
    return o;
}

static Thread *waiting(int state, u32 id)      /* the first one that waits for this object */
{
    Thread *t, *found = 0;

    for (t = s_Threads + 1; t < s_Threads + MAX_THREADS; t++) {
        if (t->state == state && t->object == (int)id && (!found || (s32)(t->order - found->order) < 0)) {
            found = t;
        }
    }
    return found;
}

static void signalSema(u32 id)
{
    Object *o = object(id, 0);
    Thread *t = waiting(ON_SEMA, id);

    if (t) {
        ready(t);
    } else if (o->count < o->max) {
        o->count++;
    }
}

static int eventMet(Object *o, u32 bits, u32 mode, u32 result)
{
    if (mode & 1 ? !(o->bits & bits) : (o->bits & bits) != bits) {
        return 0;
    }
    if (result) {
        put32(result, o->bits);
    }
    if (mode & 0x10) {
        o->bits = 0;
    }
    return 1;
}

static void setEvent(u32 id, u32 bits)
{
    Object *o = object(id, 1);
    Thread *t;

    o->bits |= bits;
    for (t = s_Threads + 1; t < s_Threads + MAX_THREADS; t++) {
        if (t->state == ON_EVENT && t->object == (int)id && eventMet(o, t->bits, t->mode, t->result)) {
            ready(t);
        }
    }
}

static void wakeup(u32 id)
{
    Thread *t = &s_Threads[id % MAX_THREADS];

    if (t->state == SLEEPING) {
        ready(t);
    } else {
        t->wakeups++;
    }
}

/* ---- texts ---- */

/* printf with arguments of the module: those behind the format, in registers and then on the stack */
static void format(const Cpu *c, char *to, u32 room, int first)
{
    const char *f = ram(c->r[A0 + first], 1);
    u32 n = 0, argument = (u32)first + 1;

    while (*f && n + 1 < room) {
        char part[16], text[128];
        u32 k = 0, value;

        if (*f != '%') {
            to[n++] = *f++;
            continue;
        }
        part[k++] = *f++;
        while (*f && strchr("-+ #0123456789.lh", *f) && k < sizeof(part) - 2) {
            if (*f != 'l' && *f != 'h') {
                part[k++] = *f;
            }
            f++;
        }
        if (*f == '%' || !*f) {
            to[n++] = '%';
            f += *f == '%';
            continue;
        }
        part[k++] = *f;
        part[k] = 0;
        value = argument < 4 ? c->r[A0 + argument] : get32(c->r[SP] + argument * 4);
        argument++;
        switch (*f++) {
        case 's':
            snprintf(text, sizeof(text), part, value ? (const char *)ram(value, 1) : "(null)");
            break;
        case 'd': case 'i': case 'u': case 'x': case 'X': case 'c': case 'o':
            snprintf(text, sizeof(text), part, value);
            break;
        default:
            snprintf(text, sizeof(text), "0x%X", value);
            break;
        }
        n += (u32)snprintf(to + n, room - n, "%s", text);
        n = n < room ? n : room - 1;
    }
    to[n] = 0;
}

static void print(const Cpu *c)
{
    char text[512];

    format(c, text, sizeof(text), 0);
    text[strcspn(text, "\r\n")] = 0;
    if (text[0]) {
        ffxLog("sound driver: %s", text);
    }
}

/* ---- the kernel and the libraries ---- */

static u32 threadCall(Cpu *c, u32 ordinal)      /* thbase */
{
    u32 *a = &c->r[A0];

    switch (ordinal) {
    case 4:      /* CreateThread: attributes, option, entry, size of the stack, priority */
        return createThread(get32(a[0] + 8), get32(a[0] + 12), (int)get32(a[0] + 16));
    case 6:
        startThread(a[0], a[1], 0);
        return 0;
    case 20:
        return s_Current ? (u32)(s_Current - s_Threads) : 0;
    case 22:     /* ReferThreadStatus: only for a list that the driver prints */
        return (u32)-1;
    case 24:
        if (s_Current->wakeups) {
            s_Current->wakeups--;
        } else {
            block(SLEEPING);
        }
        return 0;
    case 33:     /* microseconds */
        s_Current->until = s_Time + (u64)a[0] * IOP_CLOCK / 1000000;
        block(DELAYED);
        s_DelayedCount++;
        return 0;
    case 34:
        put32(a[0], (u32)s_Time);
        put32(a[0] + 4, (u32)(s_Time >> 32));
        return 0;
    }
    ffxFatal("IO processor: thbase %u is missing", ordinal);
}

static u32 semaCall(Cpu *c, u32 ordinal)      /* thsemap */
{
    u32 id = c->r[A0];

    switch (ordinal) {
    case 4:      /* CreateSema: attributes, option, count, highest count */
        return createObject(0, (s32)get32(id + 8), (s32)get32(id + 12), 0);
    case 6:
    case 7:
        signalSema(id);
        return 0;
    case 8:
        if (object(id, 0)->count > 0) {
            object(id, 0)->count--;
        } else {
            s_Current->object = (int)id;
            s_Current->order = s_Order++;
            block(ON_SEMA);
        }
        return 0;
    }
    ffxFatal("IO processor: thsemap %u is missing", ordinal);
}

static u32 eventCall(Cpu *c, u32 ordinal)      /* thevent */
{
    u32 *a = &c->r[A0];

    switch (ordinal) {
    case 4:      /* CreateEventFlag: attributes, option, bits */
        return createObject(1, 0, 0, get32(a[0] + 8));
    case 5:
        object(a[0], 1)->used = 0;
        return 0;
    case 6:
    case 7:
        setEvent(a[0], a[1]);
        return 0;
    case 8:
    case 9:
        object(a[0], 1)->bits &= a[1];
        return 0;
    case 10:
        if (!eventMet(object(a[0], 1), a[1], a[2], a[3])) {
            s_Current->object = (int)a[0];
            s_Current->bits = a[1];
            s_Current->mode = a[2];
            s_Current->result = a[3];
            block(ON_EVENT);
        }
        return 0;
    }
    ffxFatal("IO processor: thevent %u is missing", ordinal);
}

static u32 interruptCall(Cpu *c, u32 ordinal)      /* intrman */
{
    enum { ALREADY_OFF = -102 };
    u32 *a = &c->r[A0], irq = a[0] % IRQS;

    switch (ordinal) {
    case 4:      /* RegisterIntrHandler: number, mode, function, argument */
        s_Irqs[irq].handler = a[2];
        s_Irqs[irq].argument = a[3];
        return 0;
    case 5:
        s_Irqs[irq].handler = 0;
        return 0;
    case 6:
        s_Irqs[irq].enabled = 1;
        return 0;
    case 7:
        if (a[1]) {
            put32(a[1], irq);
        }
        s_Irqs[irq].enabled = 0;
        return 0;
    case 9:
        s_InterruptsOff = 0;
        return 0;
    case 17:
        put32(a[0], !s_InterruptsOff);
        if (s_InterruptsOff) {
            return (u32)ALREADY_OFF;
        }
        s_InterruptsOff = 1;
        return 0;
    case 18:
        s_InterruptsOff = !a[0];
        return 0;
    case 23:
        return (u32)s_InInterrupt;
    }
    ffxFatal("IO processor: intrman %u is missing", ordinal);
}

static u32 discCall(Cpu *c, u32 ordinal)      /* cdvdman */
{
    enum { DVD = 0x14, PAUSED = 10, DRIVE_READY = 2 };
    u32 *a = &c->r[A0];

    switch (ordinal) {
    case 6:      /* sceCdRead: sector, count, where to */
        return ffxDiscRead(a[0], a[1], ram(a[2], a[1] * DISC_SECTOR)) == 0;
    case 8:      /* sceCdGetError */
    case 11:     /* sceCdSync */
        return 0;
    case 12:
        return DVD;
    case 13:
        return DRIVE_READY;
    case 28:
        return PAUSED;
    default:     /* sceCdStandby, sceCdBreak */
        return 1;
    }
}

static u32 rpcCall(Cpu *c, u32 ordinal)      /* sifcmd */
{
    u32 *a = &c->r[A0], i;

    switch (ordinal) {
    case 17:     /* sceSifRegisterRpc: data, server, function, buffer, function to cancel, its buffer, queue */
        if (s_ServerCount == MAX_SERVERS) {
            ffxFatal("IO processor: too many servers");
        }
        s_Servers[s_ServerCount++] = (Server){ .id = a[1], .function = a[2], .buffer = a[3], .queue = get32(c->r[SP] + 24), .data = a[0] };
        return 0;
    case 19:     /* sceSifSetRpcQueue: queue, thread */
        put32(a[0], a[1]);
        return 0;
    case 20:     /* sceSifGetNextRequest: queue */
        for (i = 0; i < s_ServerCount; i++) {
            if (s_Servers[i].queue == a[0] && s_Servers[i].state == 1) {
                return s_Servers[i].data;
            }
        }
        return 0;
    case 21:     /* sceSifExecRequest: data. The thread goes on in the server's function */
        for (i = 0; i < s_ServerCount; i++) {
            if (s_Servers[i].data == a[0]) {
                s_Servers[i].state = 2;
                s_Current->server = i;
                s_Current->returnTo = c->r[RA];
                a[2] = (u32)s_Servers[i].size;
                a[1] = s_Servers[i].buffer;
                a[0] = (u32)s_Servers[i].command;
                c->r[RA] = END_OF_SERVE;
                c->pc = s_Servers[i].function;
                c->next = c->pc + 4;
                return 0;
            }
        }
        return 0;
    default:     /* start and end of the interface */
        return 0;
    }
}

/* The driver's 16 status words, when one of them has changed */
static void traceStatus(u32 to, u32 from, u32 size)
{
    static u32 last[16];
    char text[200];
    u32 i, n = 0;

    if (!ffxOptions.traceSound || ffxVsyncCount < ffxOptions.traceSound || size != sizeof(last)) {
        return;
    }
    for (i = 0; i < 16; i++) {
        u32 v = get32(from + i * 4);

        if (v != last[i] && n < sizeof(text) - 32 && i != 3 && i != 8 && i != 9 && i != 10) {      /* those are clocks */
            n += (u32)snprintf(text + n, sizeof(text) - n, " %u: %X", i, v);
        }
        last[i] = v;
    }
    if (n) {
        ffxLog("sound: status at 0x%X:%s", to, text);
    }
}

static u32 transferCall(Cpu *c, u32 ordinal)      /* sifman */
{
    u32 *a = &c->r[A0], i;

    if (ordinal != 7) {
        return (u32)-1;      /* sceSifDmaStat: complete */
    }
    for (i = 0; i < a[1]; i++) {      /* sceSifSetDma: from, to (in the memory of the EE), size, attributes */
        u32 from = get32(a[0] + i * 16), to = get32(a[0] + i * 16 + 4), size = get32(a[0] + i * 16 + 8);

        if (to) {
            traceStatus(to, from, size);
            memcpy(ffxDmaAddress(to), ram(from, size), size);
        }
    }
    return 1;
}

static u32 timerCall(Cpu *c, u32 ordinal)      /* timrman */
{
    u32 *a = &c->r[A0], i;
    Timer *t = &s_Timers[a[0] % 4];

    switch (ordinal) {
    case 4:
        for (i = 1; i < 4; i++) {
            if (!s_Timers[i].used) {
                s_Timers[i].used = 1;
                return i;
            }
        }
        return (u32)-1;
    case 20:     /* SetTimerHandler: timer, cycles, function, argument */
        t->period = a[1];
        t->handler = a[2];
        t->argument = a[3];
        return 0;
    case 22:     /* SetupHardTimer: always the system's clock */
        return 0;
    case 23:
        t->running = 1;
        t->due = s_Time + t->period;
        return 0;
    }
    ffxFatal("IO processor: timrman %u is missing", ordinal);
}

static u32 textCall(Cpu *c, u32 ordinal)      /* sysclib */
{
    u32 *a = &c->r[A0];
    char text[512];

    switch (ordinal) {
    case 19:     /* sprintf */
        format(c, text, sizeof(text), 1);
        memcpy(ram(a[0], (u32)strlen(text) + 1), text, strlen(text) + 1);
        return (u32)strlen(text);
    case 23:
        strcpy(ram(a[0], 1), ram(a[1], 1));
        return a[0];
    case 27:
        return (u32)strlen(ram(a[0], 1));
    }
    ffxFatal("IO processor: sysclib %u is missing", ordinal);
}

static void callImport(Cpu *c, u32 number)
{
    Import *import = &s_Imports[number];
    const char *library = import->library;
    u32 back = c->r[RA], result = 0, ordinal = import->ordinal;

    import->calls++;
    c->pc = back;      /* before the call: a server's function changes it */
    c->next = back + 4;
    if (!strcmp(library, "thbase")) {
        result = threadCall(c, ordinal);
    } else if (!strcmp(library, "thsemap")) {
        result = semaCall(c, ordinal);
    } else if (!strcmp(library, "thevent")) {
        result = eventCall(c, ordinal);
    } else if (!strcmp(library, "intrman")) {
        result = interruptCall(c, ordinal);
    } else if (!strcmp(library, "cdvdman")) {
        result = discCall(c, ordinal);
    } else if (!strcmp(library, "sifcmd")) {
        result = rpcCall(c, ordinal);
    } else if (!strcmp(library, "sifman")) {
        result = transferCall(c, ordinal);
    } else if (!strcmp(library, "timrman")) {
        result = timerCall(c, ordinal);
    } else if (!strcmp(library, "sysclib")) {
        result = textCall(c, ordinal);
    } else if (!strcmp(library, "stdio") || (!strcmp(library, "sysmem") && ordinal == 14)) {
        print(c);
    } else if (!strcmp(library, "sysmem")) {
        result = 0x40000;      /* free memory */
    } else if (!strcmp(library, "ioman")) {
        FFX_STUB("files on the IO processor", "cannot be opened");
        result = (u32)-1;
    } else if (strcmp(library, "loadcore") != 0) {
        ffxFatal("IO processor: the library %s is missing", library);
    }
    c->r[V0] = result;
}

/* ---- instructions ---- */

static void unknown(const Cpu *c, u32 code)
{
    ffxFatal("IO processor: unknown instruction 0x%08X at 0x%X", code, c->pc);
}

static void special(Cpu *c, u32 code, u32 target)
{
    u32 *r = c->r, s = r[code >> 21 & 31], t = r[code >> 16 & 31], d = code >> 11 & 31, shift = code >> 6 & 31, v;

    (void)target;
    switch (code & 63) {
    case 0x00: v = t << shift; break;
    case 0x02: v = t >> shift; break;
    case 0x03: v = (u32)((s32)t >> shift); break;
    case 0x04: v = t << (s & 31); break;
    case 0x06: v = t >> (s & 31); break;
    case 0x07: v = (u32)((s32)t >> (s & 31)); break;
    case 0x08: c->next = s; return;
    case 0x09: v = c->next; c->next = s; break;
    case 0x0D: ffxFatal("IO processor: break at 0x%X", c->pc);
    case 0x0F: return;
    case 0x10: v = c->hi; break;
    case 0x11: c->hi = s; return;
    case 0x12: v = c->lo; break;
    case 0x13: c->lo = s; return;
    case 0x18: {
        s64 p = (s64)(s32)s * (s32)t;

        c->lo = (u32)p;
        c->hi = (u32)((u64)p >> 32);
        return;
    }
    case 0x19: {
        u64 p = (u64)s * t;

        c->lo = (u32)p;
        c->hi = (u32)(p >> 32);
        return;
    }
    case 0x1A:
        if (!t) {
            c->lo = (s32)s < 0 ? 1 : 0xFFFFFFFF;
            c->hi = s;
        } else if (s == 0x80000000 && t == 0xFFFFFFFF) {
            c->lo = s;
            c->hi = 0;
        } else {
            c->lo = (u32)((s32)s / (s32)t);
            c->hi = (u32)((s32)s % (s32)t);
        }
        return;
    case 0x1B:
        c->lo = t ? s / t : 0xFFFFFFFF;
        c->hi = t ? s % t : s;
        return;
    case 0x20: case 0x21: v = s + t; break;
    case 0x22: case 0x23: v = s - t; break;
    case 0x24: v = s & t; break;
    case 0x25: v = s | t; break;
    case 0x26: v = s ^ t; break;
    case 0x27: v = ~(s | t); break;
    case 0x2A: v = (s32)s < (s32)t; break;
    case 0x2B: v = s < t; break;
    default: unknown(c, code); return;
    }
    if (d) {
        r[d] = v;
    }
}

/* One instruction. The one behind a branch is executed before the branch takes effect: pc and next. */
static void step(Cpu *c)
{
    u32 code = get32(c->pc), op = code >> 26, *r = c->r, s = r[code >> 21 & 31], rt = code >> 16 & 31, t = r[rt];
    u32 signedPart = (u32)(s32)(s16)code, zeroPart = code & 0xFFFF, address = s + signedPart, v;
    u32 branch = c->pc + 4 + (signedPart << 2);

    if (op == IMPORT) {
        callImport(c, code & 0xFFFF);
        return;
    }
    c->pc = c->next;
    c->next += 4;
    switch (op) {
    case 0x00: special(c, code, branch); return;
    case 0x01:
        if (rt & 0x10) {
            r[RA] = c->next;
        }
        if (rt & 1 ? (s32)s >= 0 : (s32)s < 0) {
            c->next = branch;
        }
        return;
    case 0x03: r[RA] = c->next;      /* fall through */
    case 0x02: c->next = (c->pc & 0xF0000000) | (code & 0x3FFFFFF) << 2; return;
    case 0x04: c->next = s == t ? branch : c->next; return;
    case 0x05: c->next = s != t ? branch : c->next; return;
    case 0x06: c->next = (s32)s <= 0 ? branch : c->next; return;
    case 0x07: c->next = (s32)s > 0 ? branch : c->next; return;
    case 0x08: case 0x09: v = address; break;
    case 0x0A: v = (s32)s < (s32)signedPart; break;
    case 0x0B: v = s < signedPart; break;
    case 0x0C: v = s & zeroPart; break;
    case 0x0D: v = s | zeroPart; break;
    case 0x0E: v = s ^ zeroPart; break;
    case 0x0F: v = zeroPart << 16; break;
    case 0x20: v = (u32)(s32)(s8)load(address, 1); break;
    case 0x21: v = (u32)(s32)(s16)load(address, 2); break;
    case 0x22:      /* lwl */
        v = load(address & ~3u, 4) << (24 - (address & 3) * 8);
        v |= address & 3 ? (address & 3) == 3 ? 0 : t & (0x00FFFFFFu >> (address & 3) * 8) : t & 0x00FFFFFF;
        break;
    case 0x23: v = load(address, 4); break;
    case 0x24: v = load(address, 1); break;
    case 0x25: v = load(address, 2); break;
    case 0x26:      /* lwr */
        v = load(address & ~3u, 4) >> (address & 3) * 8;
        v |= address & 3 ? t & ~(0xFFFFFFFFu >> (address & 3) * 8) : 0;
        break;
    case 0x28: store(address, t, 1); return;
    case 0x29: store(address, t, 2); return;
    case 0x2A:      /* swl */
        for (v = 0; v <= (address & 3); v++) {
            store(address - v, t >> (24 - v * 8), 1);
        }
        return;
    case 0x2B: store(address, t, 4); return;
    case 0x2E:      /* swr */
        for (v = 0; v < 4 - (address & 3); v++) {
            store(address + v, t >> v * 8, 1);
        }
        return;
    default: unknown(c, code); return;
    }
    if (rt) {
        r[rt] = v;
    }
}

/* ---- time ---- */

static u32 interrupt(u32 handler, u32 argument)
{
    static Cpu cpu;
    u32 n;

    begin(&cpu, handler, argument, 0, IOP_RAM - 0x100, END_OF_CALL);
    s_InInterrupt = 1;
    for (n = 0; cpu.pc != END_OF_CALL; n++) {
        step(&cpu);
        if (n == INTERRUPT_LIMIT) {
            ffxFatal("IO processor: the interrupt handler at 0x%X does not end (0x%X)", handler, cpu.pc);
        }
    }
    s_Instructions += n;
    s_InInterrupt = 0;
    return cpu.r[V0];
}

static int ctz64(u64 x)
{
#if defined(_MSC_VER)
    unsigned long idx;
    _BitScanForward64(&idx, x);
    return (int)idx;
#else
    return __builtin_ctzll(x);
#endif
}

void iopInterrupt(int irq)
{
    s_Irqs[irq].pending = 1;
    s_IrqPendingMask |= 1ull << (unsigned)irq;
}

static void interrupts(void)
{
    int i;

    if (s_IrqPendingMask) {
        u64 pending = s_IrqPendingMask;
        while (pending) {
            i = ctz64(pending);
            pending &= pending - 1;
            if (s_Irqs[i].pending && s_Irqs[i].enabled) {
                s_Irqs[i].pending = 0;
                s_IrqPendingMask &= ~(1ull << (unsigned)i);
                if (s_Irqs[i].handler) {
                    interrupt(s_Irqs[i].handler, s_Irqs[i].argument);
                }
            }
        }
    }
    for (i = 1; i < 4; i++) {
        Timer *t = &s_Timers[i];

        if (t->running && s_Time >= t->due) {
            u32 period = interrupt(t->handler, t->argument);

            if (!period) {
                t->running = 0;
            } else {
                t->period = period;
                t->due += period;
            }
        }
    }
}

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

/* The function of a server has returned to its thread */
static void served(Thread *t)
{
    Server *server = &s_Servers[t->server];

    server->answer = t->cpu.r[V0];
    server->state = 3;
    t->cpu.pc = t->returnTo;
    t->cpu.next = t->returnTo + 4;
}

static void run(u32 instructions)
{
    u32 n;

    for (n = 0; n < instructions; n++) {
        if ((s_Switch || !s_Current) && !s_InterruptsOff) {
            s_Switch = 0;
            s_Current = best();
        }
        if (!s_Current) {
            break;
        }
        if (s_Current->cpu.pc == END_OF_THREAD) {
            s_Current->state = DORMANT;
            s_Switch = 1;
            s_InterruptsOff = 0;
        } else if (s_Current->cpu.pc == END_OF_SERVE) {
            served(s_Current);
        } else {
            step(&s_Current->cpu);
        }
    }
    s_Instructions += n;
}

void iopStep(void)
{
    Thread *t;

    s_Time += SAMPLE_CYCLES;
    if (!s_InterruptsOff) {
        interrupts();
    }
    if (s_DelayedCount > 0) {
        for (t = s_Threads + 1; t < s_Threads + MAX_THREADS; t++) {
            if (t->state == DELAYED && s_Time >= t->until) {
                s_DelayedCount--;
                ready(t);
            }
        }
    }
    run(SLICE);
}

/* ---- modules ---- */

typedef struct Section {
    u32 name, type, flags, address, offset, size, link, info, align, entry;
} Section;

static u32 word(const u8 *p)
{
    return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24;
}

/* Adds the module's address to what the relocation names. The upper half of an address waits for its lower half. */
static void relocate(const u8 *file, const Section *s, u32 base)
{
    enum { WORD32 = 2, JUMP = 4, HIGH = 5, LOW = 6 };
    u32 high[64], waits = 0, i, k;

    for (i = 0; i < s->size / 8; i++) {
        u32 at = base + word(file + s->offset + i * 8), type = file[s->offset + i * 8 + 4], code = get32(at), target;

        switch (type) {
        case WORD32:
            put32(at, code + base);
            break;
        case JUMP:
            put32(at, (code & 0xFC000000) | (((code & 0x3FFFFFF) + (base >> 2)) & 0x3FFFFFF));
            break;
        case HIGH:
            if (waits == 64) {
                ffxFatal("IO processor: too many addresses without a lower half");
            }
            high[waits++] = at;
            break;
        case LOW:
            for (k = 0; k < waits; k++) {
                target = (get32(high[k]) << 16) + (u32)(s32)(s16)code + base;
                put32(high[k], (get32(high[k]) & 0xFFFF0000) | ((target + 0x8000) >> 16 & 0xFFFF));
            }
            waits = 0;
            put32(at, (code & 0xFFFF0000) | ((code + base) & 0xFFFF));
            break;
        }
    }
}

static void link(u32 begin, u32 end)
{
    enum { IMPORTS = 0x41E00000, EXPORTS = 0x41C00000, RETURN = 0x03E00008, JUMP = 0x08000000 };
    u32 at, stub;

    for (at = begin; at + 20 <= end; at += 4) {
        if (get32(at) == EXPORTS && !s_Exports) {
            s_Exports = at + 20;
            while (get32(s_Exports + s_ExportCount * 4)) {
                s_ExportCount++;
            }
        }
        if (get32(at) != IMPORTS) {
            continue;
        }
        for (stub = at + 20; get32(stub) == RETURN; stub += 8) {
            Import *import = &s_Imports[s_ImportCount];
            u32 ordinal = get32(stub + 4) & 0xFFFF;

            if (!memcmp(ram(at + 12, 8), "libsd\0\0", 8)) {
                if (ordinal >= s_ExportCount) {
                    ffxFatal("IO processor: libsd has no function %u", ordinal);
                }
                put32(stub, JUMP | get32(s_Exports + ordinal * 4) >> 2);
                put32(stub + 4, 0);
                continue;
            }
            if (s_ImportCount == MAX_IMPORTS) {
                ffxFatal("IO processor: too many imports");
            }
            memcpy(import->library, ram(at + 12, 8), 8);
            import->ordinal = ordinal;
            put32(stub, (u32)IMPORT << 26 | s_ImportCount++);
        }
    }
}

static int loadModule(const char *path)
{
    enum { RELOCATIONS = 9, SETTLE = SPU_RATE * 5 };
    u32 sector, size, sectors, header, count, i, thread, base = s_Free, text, memorySize;
    u8 *file;

    if (ffxDiscFind(path, &sector, &size) != 0) {
        ffxLog("sound: %s is not on the disc", path);
        return -1;
    }
    sectors = (size + DISC_SECTOR - 1) / DISC_SECTOR;
    size_t fileBytes = (size_t)sectors * DISC_SECTOR;
    file = malloc(fileBytes);
    if (!file || fileBytes < 52 || ffxDiscRead(sector, sectors, file) != 0 || memcmp(file, "\177ELF", 4) != 0) {
        ffxLog("sound: cannot read %s", path);
        free(file);
        return -1;
    }
    header = word(file + 28) + 32;      /* the second program header: what is loaded */
    if ((u64)header + 24 > fileBytes) {
        ffxLog("sound: malformed ELF program header in %s", path);
        free(file);
        return -1;
    }
    u32 textOff = word(file + header + 4);
    text = word(file + header + 16);
    memorySize = word(file + header + 20);
    if (text > memorySize || (u64)textOff + text > fileBytes) {
        ffxLog("sound: malformed ELF segment in %s", path);
        free(file);
        return -1;
    }
    memcpy(ram(base, memorySize), file + textOff, text);
    memset(ram(base + text, memorySize - text), 0, memorySize - text);
    s_Free = (base + memorySize + 0xFF) & ~0xFFu;
    count = file[48] | (u32)file[49] << 8;
    u32 shOff = word(file + 32);
    if ((u64)shOff + (u64)count * 40 > fileBytes) {
        ffxLog("sound: malformed ELF section table in %s", path);
        free(file);
        return -1;
    }
    for (i = 0; i < count; i++) {
        const u8 *p = file + shOff + i * 40;
        Section s = { word(p), word(p + 4), word(p + 8), word(p + 12), word(p + 16), word(p + 20), word(p + 24), word(p + 28), 0, 0 };

        if (s.type == RELOCATIONS) {
            relocate(file, &s, base);
        }
    }
    link(base, base + text);
    thread = createThread(base + word(file + 24), 0x1000, 8);
    free(file);
    startThread(thread, 1, 0);
    for (i = 0; s_Threads[thread].state != DORMANT; i++) {
        s16 silence[2];

        iopStep();
        spuSample(silence);
        if (i == SETTLE) {
            ffxLog("sound: %s does not start", path);
            return -1;
        }
    }
    s_Threads[thread].state = UNUSED;
    return 0;
}

int iopBoot(void)
{
    spuReset();
    return loadModule("cdrom0:\\LIBSD.IRX;1") || loadModule("cdrom0:\\IOPSOUND.IRX;1") ? -1 : 0;
}

/* ---- the game's calls ---- */

static Server *findServer(u32 id)
{
    u32 i;

    for (i = 0; i < s_ServerCount; i++) {
        if (s_Servers[i].id == id) {
            return &s_Servers[i];
        }
    }
    return 0;
}

static void dump(void)
{
    static const char *const names[] = { "unused", "dormant", "ready", "sleeping", "delayed", "semaphore", "event flag" };
    const Thread *t;
    u32 i;

    for (t = s_Threads + 1; t < s_Threads + MAX_THREADS; t++) {
        if (t->state != UNUSED) {
            ffxLog("sound: thread %d: %s %d, priority %d, entry 0x%X, at 0x%X, called from 0x%X", (int)(t - s_Threads), names[t->state],
                   t->object, t->priority, t->entry, t->cpu.pc, t->cpu.r[RA]);
        }
    }
    for (i = 0; i < s_ServerCount; i++) {
        ffxLog("sound: server 0x%X: state %d, command 0x%X", s_Servers[i].id, s_Servers[i].state, s_Servers[i].command);
    }
    for (i = 0; i < s_ImportCount; i++) {
        if (s_Imports[i].calls) {
            ffxLog("sound: %s %u: %u calls", s_Imports[i].library, s_Imports[i].ordinal, s_Imports[i].calls);
        }
    }
    ffxLog("sound: interrupts %s", s_InterruptsOff ? "off" : "on");
}

int iopCall(u32 id, int command, const void *send, int sendSize, void *receive, int receiveSize)
{
    Server *server = findServer(id);

    if (!server) {
        return -1;
    }
    if (server->state) {
        dump();
        ffxFatal("IO processor: command 0x%X for 0x%X, but 0x%X still runs", command, id, server->command);
    }
    if (sendSize > 0) {
        u8 *dst = ram(server->buffer, (u32)sendSize);

        memcpy(dst, send, (size_t)sendSize);
        /* The original Japanese IOPSOUND driver numbers SpuMemorySortSwitch as 4 (vs 5)
         * and the contiguous command group starting at SoundMuteSet as 7 (vs 9). */
        if (id == 0x1000 && command == 0 && (ffxRegion->flags & FFX_RFLAG_SQS_JP_CMD_IDS)) {
            int off = 0;

            while (off + 32 <= sendSize) {
                u32 cmdId;
                int step = 32;

                memcpy(&cmdId, dst + off, 4);
                if (cmdId == 0x34) {
                    step = 128;
                } else if (cmdId == 0xE) {
                    step = 64;
                }
                if (cmdId == 5) {
                    cmdId = 4;
                    memcpy(dst + off, &cmdId, 4);
                } else if (cmdId >= 9) {
                    cmdId -= 2;
                    memcpy(dst + off, &cmdId, 4);
                }
                off += step;
            }
        }
    }
    if (ffxOptions.traceSound && ffxVsyncCount >= ffxOptions.traceSound) {
        const u32 *w = send;
        int k;

        if (command || id != 0x1000) {
            ffxLog("sound: call 0x%X of 0x%X", command, id);
        }
        for (k = 0; !command && id == 0x1000 && k + 32 <= sendSize; k += 32, w += 8) {
            ffxLog("sound: command 0x%X: %X %X %X %X %X %X %X", w[0], w[1], w[2], w[3], w[4], w[5], w[6], w[7]);
        }
    }
    server->command = command;
    server->size = sendSize;
    server->receive = receive;
    server->receiveSize = receiveSize;
    server->state = 1;
    wakeup(get32(server->queue));
    run(SLICE);
    return 0;
}

int iopDone(u32 id)
{
    Server *server = findServer(id);

    if (!server || !server->state) {
        return 1;
    }
    if (server->state != 3) {
        return 0;
    }
    server->state = 0;
    if (server->receiveSize > 0 && server->answer) {
        memcpy(server->receive, ram(server->answer, (u32)server->receiveSize), (size_t)server->receiveSize);
    }
    return 1;
}

u32 iopIoChecksum(void)
{
    return ffxChecksum(s_Io, sizeof(s_Io));
}

void iopReport(void)
{
    ffxLog("sound: the IO processor executed %llu instructions", s_Instructions);
}
