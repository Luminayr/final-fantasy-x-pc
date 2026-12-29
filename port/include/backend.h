#ifndef FFX_BACKEND_H
#define FFX_BACKEND_H

/* What a renderer and a sound system have to supply. The platform layer calls these functions when the program has started
 * a transfer or a call; to the program it is complete when they return. The default backends (null_backend.c) log the first
 * use and do nothing. All calls come from the thread that runs the game. */
#include "common.h"
#include "ffx/types.h"

enum { FFX_DMA_VIF0, FFX_DMA_VIF1, FFX_DMA_GIF, FFX_DMA_FROM_IPU, FFX_DMA_TO_IPU, FFX_DMA_FROM_SPR = 8, FFX_DMA_TO_SPR };

typedef struct FfxDma {
    int channel;
    int chain;                 /* data is a chain of DMA tags; quadwords is then 0. Addresses in the tags are PS2 addresses */
    int toMemory;              /* the GS sends to the program, through VIF1 */
    const void *data;
    u32 quadwords;
    int tags;                  /* the upper half of each tag goes to the VIF as well (TTE) */
} FfxDma;

typedef struct FfxDisplay {
    u64 pmode, smode2, dispfb, display, bgcolor;
    int aspect;                /* FFX_ASPECT_* that the frame was drawn for */
} FfxDisplay;

typedef struct FfxGraphics {
    void (*reset)(void);
    void (*dma)(const FfxDma *transfer);
    void (*fifo)(int channel, const void *data, u32 quadwords);                 /* MFIFO: a finished piece of the VIF1 chain */
    void (*display)(const FfxDisplay *display);                                 /* the next frame is ready to be shown */
    int (*solid)(void);                                                         /* has any 3D geometry been submitted since the last call? may be 0 */
    void (*squeeze)(float width);                                               /* from now on windows are drawn so much narrower; may be 0 */
    void (*store)(u64 bitbltbuf, u64 trxpos, u64 trxreg, void *out, u32 size);  /* read back a rectangle of GS memory */
    /* An IPU command. control is the IPU_CTRL register, whose status bits the function sets; returns the result (IPU_CMD) */
    u32 (*ipu)(u32 command, u32 *control);
    void (*vsync)(unsigned int count);
    void (*hudShift)(int pixels);                                               /* temporary horizontal shift for squeezed HUD; may be 0 */
} FfxGraphics;

typedef struct FfxSound {
    /* A remote procedure call to the sound driver on the IO processor. server is 0x1000 or 0x1001. The answer may come later:
     * receive must stay valid until done says so. */
    void (*call)(u32 server, int command, const void *send, int sendSize, void *receive, int receiveSize);
    /* Whether the call has ended. wait: lets time pass for the driver, up to one vertical blank, until it has. 0: always */
    int (*done)(u32 server, int wait);
    void (*transfer)(u32 iopAddress, const void *data, int size);
    void (*vsync)(unsigned int count);
} FfxSound;

extern const FfxGraphics *ffxGraphics;
extern const FfxSound *ffxSound;

#endif
