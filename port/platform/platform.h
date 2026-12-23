#ifndef FFX_PLATFORM_H
#define FFX_PLATFORM_H

/* Internal interface between the files of the platform layer. See docs/PLATFORM.md. */
#include "common.h"
#include "ffx/types.h"
#include "ffx/dma_channel.h"

/* ---- options (main.c) ---- */
typedef struct FfxOptions {
    const char *disc;          /* disc image */
    const char *executable;    /* SCES_504.90, if it is not taken from the disc */
    const char *card;          /* folder that serves as the memory card in slot 1 */
    const char *padScript;
    const char *clock;         /* fixed date and time, YYYYMMDDhhmmss */
    unsigned int frames;       /* stop after this many swaps of the display buffer, 0: never */
    unsigned int vsyncs;       /* stop after this many vertical blanks, 0: never */
    int checkHeap;             /* walk the main heap at every vertical blank */
    const char *effects;       /* run these effects in the first battle after effectStart: "3,5-9" */
    int eventEffects;          /* as effects of an event, not of a character's command */
    unsigned int effectActor;
    int loseBattle;            /* the party dies at effectStart */
    unsigned int effectTargets; /* one bit for each fighter */
    unsigned int effectStart;  /* vertical blank */
    unsigned int effectTime;   /* vertical blanks until an effect must have ended */
    int hangSeconds;           /* report a hang after this time without a vertical blank, 0: never */
} FfxOptions;
extern FfxOptions ffxOptions;
void ffxStop(const char *reason);      /* prints how far the program came and exits */
extern unsigned int ffxFrameCount;     /* swaps of the display buffer */

/* ---- log (log.c) ---- */
#define FFX_PRINTF(a, b) __attribute__((format(printf, a, b)))
void ffxLog(const char *format, ...) FFX_PRINTF(1, 2);
void ffxFatal(const char *format, ...) FFX_PRINTF(1, 2) __attribute__((noreturn));
/* Something that has no implementation. Logged the first time, counted, and listed when the program stops. */
typedef struct FfxStub {
    const char *name, *what;
    unsigned int calls;
    struct FfxStub *next;
} FfxStub;
void ffxStubCalled(FfxStub *stub);
void ffxStubSummary(void);
#define FFX_STUB(name, what) do { static FfxStub stub = { name, what, 0, 0 }; ffxStubCalled(&stub); } while (0)

/* ---- threads and time (kernel.c) ---- */
extern unsigned int ffxVsyncCount;
void ffxPoll(void);            /* called by every function that game code may call in a loop to wait for something */
void ffxWaitVsync(void);       /* the calling thread waits for the next vertical blank without giving up its turn */
int ffxInInterrupt(void);
void ffxKernelDump(void);

/* ---- what happens at a vertical blank, in this order ---- */
void ffxHardwareVsync(void);
void ffxCdVsync(void);
void ffxSifVsync(void);
void ffxPadVsync(void);
void ffxWatchGame(void);
void ffxEffectTest(void);

/* ---- hardware (hardware.c) ---- */
void ffxDmaStart(int channel, const void *data, u32 quadwords, int chain);
void *ffxDmaAddress(u32 address);      /* host pointer for a MADR or TADR value */

/* ---- disc (disc.c) ---- */
enum { DISC_SECTOR = 2048 };
int ffxDiscOpen(const char *path);                                   /* 0 on success */
int ffxDiscRead(u32 sector, u32 count, void *buffer);                /* 0 on success */
int ffxDiscFind(const char *path, u32 *sector, u32 *size);           /* a file of the ISO 9660 file system; 0 if found */

#endif
