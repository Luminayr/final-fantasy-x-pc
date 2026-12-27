/* libcdvd: reads from the disc image. A read fills the buffer at once and is reported complete at the next vertical blank,
 * or earlier if the program waits for it. */
#include "platform.h"
#include "mods.h"
#include <string.h>
#include <time.h>

typedef void (*CdCallback)(int);
enum { CD_READ = 1, DISK_PS2DVD = 0x14, STAT_PAUSE = 10, STAT_READ = 6, ERROR_READ = 0x30, NOT_READY = 6, READY = 2 };

static CdCallback s_Callback;
static int s_Pending, s_Error;

static void complete(void)
{
    if (s_Pending) {
        s_Pending = 0;
        if (s_Callback) {
            s_Callback(CD_READ);
        }
    }
}

void ffxCdVsync(void)
{
    complete();
}

int sceCdInit(int mode)
{
    (void)mode;
    return 1;
}

int sceCdInitEeCB(int priority, void *stack, int size)
{
    (void)priority, (void)stack, (void)size;
    return 1;
}

CdCallback sceCdCallback(CdCallback callback)
{
    CdCallback old = s_Callback;

    s_Callback = callback;
    return old;
}

/* The game asks for sectors of 2048 bytes only */
int sceCdRead(int sector, int count, void *buffer, const u8 *mode)
{
    int mod;

    if (s_Pending) {
        return 0;
    }
    if (mode[2] != 0) {
        ffxFatal("sceCdRead with sector format %d", mode[2]);
    }
    mod = ffxModDiscReadSectors((u32)sector, (u32)count, buffer);
    if (mod > 0) {
        s_Error = 0;
    } else if (mod < 0) {
        s_Error = ERROR_READ;
    } else {
        s_Error = ffxDiscRead(sector, count, buffer) == 0 ? 0 : ERROR_READ;
    }
    if (s_Error) {
        ffxLog("sceCdRead: cannot read %d sectors at %d", count, sector);
    }
    s_Pending = 1;
    return 1;
}

int sceCdSync(int mode)
{
    if (mode == 0 || mode == 0x10) {
        while (s_Pending) {
            ffxWaitVsync();
        }
    }
    ffxPoll();
    return s_Pending;
}

int sceCdBreak(void)
{
    s_Pending = 0;
    return 1;
}

int sceCdDiskReady(int mode)
{
    if (mode == 0) {
        sceCdSync(0);
    }
    ffxPoll();
    return s_Pending ? NOT_READY : READY;
}

int sceCdGetDiskType(void)
{
    return DISK_PS2DVD;
}

int sceCdGetError(void)
{
    return s_Error;
}

int sceCdStatus(void)
{
    ffxPoll();
    return s_Pending ? STAT_READ : STAT_PAUSE;
}

int sceCdMmode(int media)
{
    (void)media;
    return 1;
}

int sceCdSeek(int sector)
{
    (void)sector;
    return 1;
}

int sceCdStandby(void)
{
    return 1;
}

int sceCdPause(void)
{
    return 1;
}

int sceCdPowerOff(int *result)
{
    if (result) {
        *result = 0;
    }
    ffxStop("the program switched the console off");
    return 1;
}

/* Called when the power button is pressed, which does not exist here */
void *sceCdPOffCallback(void (*callback)(int), int arg)
{
    (void)callback, (void)arg;
    return 0;
}

int sceCdSearchFile(void *info, const char *name)
{
    struct { u32 sector, size; char name[16]; u8 date[8]; } *file = info;
    u32 virt;

    memset(file, 0, sizeof(*file));
    virt = ffxModDiscVirtualSector(name, &file->size);
    if (virt) {
        file->sector = virt;
        return 1;
    }
    if (ffxDiscFind(name, &file->sector, &file->size) != 0) {
        ffxLog("sceCdSearchFile: %s is not on the disc", name);
        return 0;
    }
    return 1;
}

static u8 bcd(int v)
{
    return (u8)(v / 10 % 10 << 4 | v % 10);
}

/* Status, second, minute, hour, 0, day, month, year. */
int sceCdReadClock(u8 *clock)
{
    int i;

    clock[0] = clock[4] = 0;
    if (ffxOptions.clock && strlen(ffxOptions.clock) == 14) {
        static const u8 place[] = { 7, 6, 5, 3, 2, 1 };

        for (i = 0; i < 6; i++) {
            clock[place[i]] = (u8)((ffxOptions.clock[2 + i * 2] - '0') << 4 | (ffxOptions.clock[3 + i * 2] - '0'));
        }
    } else {
        time_t now = time(0) + 9 * 3600;      /* the console's clock runs on Japanese time */
        struct tm *t = gmtime(&now);

        clock[1] = bcd(t->tm_sec);
        clock[2] = bcd(t->tm_min);
        clock[3] = bcd(t->tm_hour);
        clock[5] = bcd(t->tm_mday);
        clock[6] = bcd(t->tm_mon + 1);
        clock[7] = bcd(t->tm_year);
    }
    return 1;
}
