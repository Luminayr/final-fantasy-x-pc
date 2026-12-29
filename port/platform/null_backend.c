/* The default backends: no picture and no sound. */
#include "platform.h"
#include "backend.h"
#include "../graphics/gs.h"
#include <string.h>

static void graphicsReset(void)
{
    vifReset();
}

static void graphicsDma(const FfxDma *transfer)
{
    switch (transfer->channel) {
    case FFX_DMA_VIF0:
        vifDma(transfer);
        break;
    case FFX_DMA_VIF1:
        if (transfer->toMemory) {
            FFX_STUB("DMA from the GS", "the memory is not changed");
        } else {
            FFX_STUB("DMA to VIF1", "nothing is drawn");
        }
        break;
    case FFX_DMA_GIF:
        FFX_STUB("DMA to the GIF", "nothing is drawn");
        break;
    default:
        FFX_STUB("DMA of the IPU", "movies are not decoded");
        break;
    }
}

static void graphicsFifo(int channel, const void *data, u32 quadwords)
{
    (void)channel, (void)data, (void)quadwords;
    FFX_STUB("MFIFO to VIF1", "nothing is drawn");
}

static void graphicsDisplay(const FfxDisplay *display)
{
    (void)display;
}

static void graphicsStore(u64 bitbltbuf, u64 trxpos, u64 trxreg, void *out, u32 size)
{
    (void)bitbltbuf, (void)trxpos, (void)trxreg;
    FFX_STUB("sceGsExecStoreImage", "reading GS memory gives black");
    memset(out, 0, size);
}

/* Reads no bit stream: every command finds the start code that ends the picture, so each picture of a movie ends after its
 * first macroblock. */
static u32 graphicsIpu(u32 command, u32 *control)
{
    enum { START_CODE = 0x8000, VDEC = 3, END_OF_SLICE = 4 };

    FFX_STUB("IPU command", "every picture of a movie ends at once");
    *control |= START_CODE;
    return command >> 28 == VDEC ? END_OF_SLICE : 0;
}

static void vsync(unsigned int count)
{
    (void)count;
}

/* The driver writes 16 status words into the game's memory at this address, all the time */
static u32 *s_SoundStatus;

/* Plays nothing, so every status in the reply is 0 */
static void soundCall(u32 server, int command, const void *send, int sendSize, void *receive, int receiveSize)
{
    memset(receive, 0, receiveSize);
    if (server == 0x1001 && command == 0 && sendSize >= 8 && receiveSize >= 4) {
        memcpy(receive, (const u8 *)send + 4, 4);      /* SqsReportStandby: this many requests are done */
        return;
    }
    if (server == 0x1000 && command == 1 && sendSize >= 8) {
        s_SoundStatus = ffxHostAddress(((const u32 *)send)[1]);
    }
    FFX_STUB("sound driver", "calls are accepted, nothing is played");
}

static void soundTransfer(u32 iopAddress, const void *data, int size)
{
    (void)iopAddress, (void)data, (void)size;
    FFX_STUB("sceSifSetDma", "sound data is dropped");
}

/* Music, voices and streams end at the vertical blank after their start: the event scripts wait for the end of a voice. */
static void soundVsync(unsigned int count)
{
    (void)count;
    if (s_SoundStatus) {
        memset(s_SoundStatus, 0, 16 * sizeof(u32));
    }
}

static const FfxGraphics s_Graphics = {
    graphicsReset, graphicsDma, graphicsFifo, graphicsDisplay, 0, 0, graphicsStore, graphicsIpu, vsync, 0,
};
static const FfxSound s_Sound = { soundCall, 0, soundTransfer, soundVsync };
const FfxGraphics *ffxGraphics = &s_Graphics;
const FfxSound *ffxSound = &s_Sound;
