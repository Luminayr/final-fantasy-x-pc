/* Hardware registers and DMA. The registers are plain memory (ffxRegisters). ffxHardware, through which the game takes the
 * address of a register for each access, first finishes what was started by the writes since the last call: every transfer
 * is complete as soon as the program looks. */
#include "platform.h"
#include "backend.h"
#include "game_libc.h"
#include "ffx/platform_cd.h"
#include "game_libc_end.h"
#include <string.h>

enum { CHCR_DIR = 1, CHCR_CHAIN = 4, CHCR_MODE = 0xC, CHCR_TTE = 0x40, CHCR_STR = 0x100 };
enum { D_CTRL = 0x1000E000, D_STAT = 0x1000E010, D_RBSR = 0x1000E040, D_RBOR = 0x1000E050, D_ENABLER = 0x1000F520, D_ENABLEW = 0x1000F590 };
enum { IPU_CMD = 0x10002000, IPU_CTRL = 0x10002010, IPU_BUSY = 0x80000000u, IPU_RESET = 0x40000000, IPU_STATUS = 0xC000, T0_COUNT = 0x10000000, GS_CSR = 0x12001000 };
enum { CSR_SIGNAL = 1, CSR_FINISH = 2, CSR_HSINT = 4, CSR_VSINT = 8, CSR_FIELD = 0x2000, CSR_EMPTY = 0x4000 };

#define REG(address) (*(volatile u32 *)ffxRegister(address))

static const u32 s_Channels[10] = {
    0x10008000, 0x10009000, 0x1000A000, 0x1000B000, 0x1000B400, 0x1000C000, 0x1000C400, 0x1000C800, 0x1000D000, 0x1000D400,
};
static u32 s_Status, s_Csr = CSR_FINISH | CSR_EMPTY | 0x551B0000;
static u32 s_LastAddress, s_IpuResult;

static DmaChannelRegs *channel(int i)
{
    return ffxRegister(s_Channels[i]);
}

void *ffxDmaAddress(u32 address)
{
    if (address & 0x80000000u) {
        return ffxScratchpad + (address & (FFX_SCRATCHPAD_SIZE - 1));
    }
    if ((address & 0x70000000u) == FFX_SCRATCHPAD) {
        return ffxHostAddress(address);
    }
    return ffxHostAddress(address & 0x0FFFFFFF);
}

/* Between the scratchpad and memory. In MFIFO mode the memory is a ring that VIF1 reads: it takes the data at once. */
static void copyScratchpad(int i, DmaChannelRegs *c, void *memory, u32 quadwords)
{
    u32 at = c->sadr & (FFX_SCRATCHPAD_SIZE - 1), size = quadwords * 16, k;
    int ring = i == FFX_DMA_FROM_SPR && (REG(D_CTRL) & 0xC) == 8;

    if (at + size > FFX_SCRATCHPAD_SIZE) {
        ffxFatal("a scratchpad transfer of 0x%X bytes at 0x%X", size, at);
    }
    if (ring) {
        for (k = 0; k < size; k += 16) {
            u32 to = REG(D_RBOR) | (((u32)c->madr + k) & REG(D_RBSR));

            memcpy(ffxDmaAddress(to), ffxScratchpad + at + k, 16);
        }
        c->madr = REG(D_RBOR) | ((c->madr + size) & REG(D_RBSR));
        channel(FFX_DMA_VIF1)->tadr = c->madr;
        ffxGraphics->fifo(FFX_DMA_VIF1, ffxScratchpad + at, quadwords);
    } else {
        if (i == FFX_DMA_FROM_SPR) {
            memcpy(memory, ffxScratchpad + at, size);
        } else {
            memcpy(ffxScratchpad + at, memory, size);
        }
        c->madr += size;
    }
    c->sadr = (at + size) & (FFX_SCRATCHPAD_SIZE - 1);
}

void ffxDmaStart(int i, const void *data, u32 quadwords, int chain)
{
    DmaChannelRegs *c = channel(i);

    if (i >= FFX_DMA_FROM_SPR) {
        if (chain) {
            ffxFatal("chain transfer on scratchpad channel %d", i);
        }
        copyScratchpad(i, c, (void *)data, quadwords);
    } else if (chain || quadwords) {
        FfxDma transfer = { i, chain, i == FFX_DMA_VIF1 && !(c->chcr.word & CHCR_DIR), data, quadwords, (c->chcr.word & CHCR_TTE) != 0 };

        ffxGraphics->dma(&transfer);
    }
    c->qwc = 0;
    c->chcr.word &= ~CHCR_STR;
    s_Status |= 1u << i;
    REG(D_STAT) = s_Status;
}

static void settle(void)
{
    u32 value;
    int i;

    value = REG(D_STAT);
    if (value != s_Status) {      /* writing 1 clears the lower half and flips the upper half */
        s_Status = (s_Status & ~(value & 0xFFFF)) ^ (value & 0xFFFF0000);
        REG(D_STAT) = s_Status;
    }
    for (i = 0; i < 10; i++) {
        DmaChannelRegs *c = channel(i);

        if (!(c->chcr.word & CHCR_STR)) {
            continue;
        }
        if (i == FFX_DMA_VIF1 && (REG(D_CTRL) & 0xC) == 8) {      /* reads the MFIFO, see copyScratchpad */
            c->chcr.word &= ~CHCR_STR;
        } else if ((c->chcr.word & CHCR_MODE) == CHCR_CHAIN) {
            ffxDmaStart(i, ffxDmaAddress(c->tadr), 0, 1);
        } else {
            ffxDmaStart(i, c->qwc || i >= FFX_DMA_FROM_SPR ? ffxDmaAddress(c->madr) : 0, c->qwc, 0);
        }
    }
    if (REG(IPU_CTRL) & (IPU_BUSY | IPU_RESET)) {
        u32 control = 0;

        if (REG(IPU_CTRL) & IPU_RESET) {
            ffxGraphics->ipu(0, &control);      /* the command BCLR: forgets the data */
        }
        REG(IPU_CTRL) &= ~(IPU_BUSY | IPU_RESET | IPU_STATUS);
    }
    if (REG(IPU_CMD) != s_IpuResult) {      /* a command was written */
        u32 control = REG(IPU_CTRL);

        REG(IPU_CMD) = s_IpuResult = ffxGraphics->ipu(REG(IPU_CMD), &control);
        REG(IPU_CTRL) = control;
    }
    REG(D_ENABLER) = REG(D_ENABLEW);
}

void *ffxHardware(unsigned int address)
{
    void *p = ffxRegister(address);

    if (!p) {
        ffxFatal("no hardware register at 0x%X", address);
    }
    settle();
    if (address == s_LastAddress) {
        ffxPoll();
    }
    s_LastAddress = address;
    if (address >> 12 == GS_CSR >> 12) {
        REG(GS_CSR) = s_Csr;      /* writes only clear events; all of them have happened again when the program looks */
    } else if ((address & ~0x1800u) == T0_COUNT) {
        REG(address) = (REG(address) + 16) & 0xFFFF;      /* time passes while the program looks at a timer */
    }
    return p;
}

void ffxHardwareVsync(void)
{
    settle();
    s_Csr = (s_Csr ^ CSR_FIELD) | CSR_VSINT;
    REG(GS_CSR) = s_Csr;
    ffxGraphics->vsync(ffxVsyncCount);
}

/* ---- libdma ---- */

DmaChannel *sceDmaGetChan(int id)
{
    return (u32)id < 10 ? (DmaChannel *)channel(id) : 0;
}

static int channelIndex(DmaChannel *c)
{
    int i;

    settle();
    for (i = 0; i < 10; i++) {
        if (c == (DmaChannel *)channel(i)) {
            return i;
        }
    }
    ffxFatal("%p is not a DMA channel", (void *)c);
}

int sceDmaReset(int mode)
{
    int old = REG(D_CTRL) & 1, i;

    settle();
    for (i = 0; i < 10; i++) {
        memset(channel(i), 0, sizeof(DmaChannelRegs));
    }
    s_Status = 0;
    REG(D_STAT) = 0;
    REG(D_CTRL) = mode == 1;
    return old;
}

void sceDmaSend(DmaChannel *c, const void *chain)
{
    int i = channelIndex(c);

    c->chcr.word = (c->chcr.word & ~CHCR_MODE) | CHCR_CHAIN | CHCR_DIR;
    /* Some effects use the DMA alias of the scratchpad, including its high SPR bit. */
    if ((uptr)chain - 0xF0000000u < FFX_SCRATCHPAD_SIZE) {
        chain = ffxDmaAddress((u32)(uptr)chain);
    }
    ffxDmaStart(i, chain, 0, 1);
}

void sceDmaSendN(DmaChannel *c, const void *data, int count)
{
    int i = channelIndex(c);

    c->chcr.word = (c->chcr.word & ~CHCR_MODE) | CHCR_DIR;
    ffxDmaStart(i, data, count, 0);
}

void sceDmaRecvN(DmaChannel *c, void *data, int count)
{
    int i = channelIndex(c);

    c->chcr.word &= ~(CHCR_MODE | CHCR_DIR);
    ffxDmaStart(i, data, count, 0);
}

int sceDmaSync(DmaChannel *c, int mode, int timeout)
{
    (void)c, (void)mode, (void)timeout;
    settle();
    return 0;
}

/* ---- libipu: there is no image processing unit ---- */

void sceIpuInit(void)
{
    settle();
    REG(IPU_CTRL) = 0;
}

u32 sceIpuSync(int mode, int timeout)
{
    (void)mode, (void)timeout;
    settle();
    return 0;
}

void FlushCache(int mode)
{
    (void)mode;
}
