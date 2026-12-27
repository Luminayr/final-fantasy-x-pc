/* libgraph: display and drawing environments. The functions that fill packets come from the decompilation (src/sdk/libgraph);
 * those that drive the hardware are replaced. */
#include "platform.h"
#include "ffx_features.h"
#include "ffx_debug_menus.h"
#include "backend.h"
#include "ffx/gs_image.h"

extern GsGParam g_SceGsGParam;

/*
 * Adapted from the ICO decompilation (third-party code; notice below).
 *
 * sceGsSetDefDispEnv (sceGsSetDefDispEnv) and the view type GsDispEnvWords declared
 * with it are adapted from the ICO decompilation's sce/libgraph/graph003.c and
 * sce/libgraph/libgraph.h: renamed to this project's names, using this unit's
 * GsGParam view and data declarations, and with the two interlaced dy terms
 * written as plain statements instead of statement expressions.
 * The notice applies to these parts; it does not relicense the rest of this
 * file or the repository.
 *
 * Source: https://github.com/nathanialf/ico.git, commit 5ebb9a4bd285ff63dac17ad5689a41c1a8663442,
 * LICENSE sha256 5863dd400e983ed3da8f00cca4ed44da13df942968a806a6d7834d2f7ca3547a
 *
 * MIT License
 *
 * Copyright (c) 2026 the ico decompilation contributors
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

typedef long long GsLong;


/* PMODE, SMODE2, DISPFB, DISPLAY and BGCOLOR, one 64-bit word each: GsDispEnv below, with DISPFB as a plain word. */
typedef struct GsDispEnvWords {
    GsLong pmode;
    GsLong smode2;
    GsLong dispfb;
    GsLong display;
    GsLong bgcolor;
} GsDispEnvWords;

GsGParam *sceGsGetGParam(void)
{
    return &g_SceGsGParam;
}

void sceGsSetDefDispEnv(SgDispEnv *env, s16 psm, s16 w, s16 h, s16 dx, s16 dy)
{
    GsVideoMode *gp = &sceGsGetGParam()->fields;

    GsDispEnvWords *disp = (GsDispEnvWords *)env;
    disp->pmode = 0x66;
    if (gp->interlace != 0) {
        if (gp->ffmode != 0) {
            disp->smode2 = 3;
        } else {
            disp->smode2 = 1;
        }
    } else {
        disp->smode2 = 2;
    }
    disp->dispfb = ((GsLong)(psm & 0xF) << 15) | ((GsLong)(((w + 0x3F) >> 6) & 0x3F) << 9);

    if (gp->omode == 2) {
        if (gp->interlace == 1) {
            int e;
            GsLong ddy;
            int q;
            GsLong magh;
            GsLong ddx;
            GsLong dw;
            GsLong display;

            e = dy + 0x32;
            ddy = (GsLong)(e & 0xFFF) << 12;
            q = (w + 0x9FF) / w;
            magh = (GsLong)(q - 1) << 23;
            ddx = ((GsLong)(dx * q) + 0x27C) & 0xFFF;
            dw = (GsLong)(q * w - 1) << 32;

            if (gp->ffmode) {
                display = magh | dw | (ddx | (GsLong)(h * 2 - 1) << 44) | ddy;
            } else {
                display = magh | dw | (ddx | (GsLong)(h - 1) << 44) | ddy;
            }
            disp->display = display;
        } else {
            int q = (w + 0x9FF) / w;
            GsLong dh = (GsLong)(h - 1) << 44;

            disp->display = (GsLong)(q - 1) << 23 | (GsLong)(q * w - 1) << 32 |
                            ((((GsLong)(dx * q) + 0x27C) & 0xFFF) | dh) |
                            (GsLong)((dy + 0x19) & 0xFFF) << 12;
        }
    } else if (gp->omode == 3) {
        if (gp->interlace == 1) {
            int e;
            GsLong ddy;
            int q;
            GsLong magh;
            GsLong ddx;
            GsLong dw;
            GsLong display;

            e = dy + 0x48;
            ddy = (GsLong)(e & 0xFFF) << 12;
            q = (w + 0x9FF) / w;
            magh = (GsLong)(q - 1) << 23;
            ddx = ((GsLong)(dx * q) + 0x290) & 0xFFF;
            dw = (GsLong)(q * w - 1) << 32;

            if (gp->ffmode) {
                display = magh | dw | (ddx | (GsLong)(h * 2 - 1) << 44) | ddy;
            } else {
                display = magh | dw | (ddx | (GsLong)(h - 1) << 44) | ddy;
            }
            disp->display = display;
        } else {
            int q = (w + 0x9FF) / w;
            GsLong dh = (GsLong)(h - 1) << 44;

            disp->display = (GsLong)(q - 1) << 23 | (GsLong)(q * w - 1) << 32 |
                            ((((GsLong)(dx * q) + 0x290) & 0xFFF) | dh) |
                            (GsLong)((dy + 0x24) & 0xFFF) << 12;
        }
    } else {
        ffxLog("sceGsSetDefDispEnv: display mode %d", gp->omode);
    }
    disp->bgcolor = 0;
}

static s16 sceGszbufaddr(s16 format, s16 width, s16 height) {
    GsGParam *state = sceGsGetGParam();
    int columns = (width + 63) / 64;
    int rows;
    if (format & 2) rows = (height + 63) / 64;
    else rows = (height + 31) / 32;
    if ((state->packed[0] & 0x0000ffff0000ffffULL) == 1) return columns * rows;
    return columns * rows * 2;
}

int sceGsSetDefDrawEnv(SgDrawEnv *p, s16 psm, s16 w, s16 h, s16 ztest, s16 zpsm)
{
    p->ad.frame.reg = 0x4C;
    p->ad.frame.data = ((unsigned long long)(((w + 63) >> 6) & 0x3F) << 16) | ((unsigned long long)(psm & 0xF) << 24);
    p->ad.zbuf.reg = 0x4E;
    if (ztest == 0) {
        p->ad.zbuf.data = sceGszbufaddr(psm, w, h) | ((unsigned long long)(zpsm & 0xF) << 24) | (1ULL << 32);
    } else {
        p->ad.zbuf.data = sceGszbufaddr(psm, w, h) | ((unsigned long long)(zpsm & 0xF) << 24);
    }
    p->ad.xyoffset.reg = 0x18;
    p->ad.xyoffset.data = ((0x800ULL - (s16)(w >> 1)) << 4) | ((0x800ULL - (s16)(h >> 1)) << 36);
    p->ad.scissor.reg = 0x40;
    p->ad.scissor.data = ((unsigned long long)(w - 1) << 16) | ((unsigned long long)(s16)(h - 1) << 48);
    p->ad.prmodecont.reg = 0x1A;
    p->ad.prmodecont.data |= 1;
    p->ad.colclamp.reg = 0x46;
    p->ad.colclamp.data |= 1;
    p->ad.dthe.reg = 0x45;
    if (psm & 2) {
        p->ad.dthe.data |= 1;
    } else {
        p->ad.dthe.data &= ~1ULL;
    }
    p->ad.test.reg = 0x47;
    if (ztest != 0) {
        p->ad.test.data = ((unsigned long long)(ztest & 3) << 17) | 0x10000;
    } else {
        p->ad.test.data = 0x30000;
    }
    SYNC();
    return 8;
}

int sceGsSetDefDrawEnv2(SgDrawEnv *p, s16 psm, s16 w, s16 h, s16 ztest, s16 zpsm)
{
    p->ad.frame.reg = 0x4D;
    p->ad.frame.data = ((unsigned long long)((w >> 6) & 0x3F) << 16) | ((unsigned long long)(psm & 0xF) << 24);
    p->ad.zbuf.reg = 0x4F;
    if (ztest == 0) {
        p->ad.zbuf.data = sceGszbufaddr(psm, w, h) | ((unsigned long long)(zpsm & 0xF) << 24) | (1ULL << 32);
    } else {
        p->ad.zbuf.data = sceGszbufaddr(psm, w, h) | ((unsigned long long)(zpsm & 0xF) << 24);
    }
    p->ad.xyoffset.reg = 0x19;
    p->ad.xyoffset.data = ((0x800ULL - (s16)(w >> 1)) << 4) | ((0x800ULL - (s16)(h >> 1)) << 36);
    p->ad.scissor.reg = 0x41;
    p->ad.scissor.data = ((unsigned long long)(w - 1) << 16) | ((unsigned long long)(s16)(h - 1) << 48);
    p->ad.prmodecont.reg = 0x1A;
    p->ad.prmodecont.data |= 1;
    p->ad.colclamp.reg = 0x46;
    p->ad.colclamp.data |= 1;
    p->ad.dthe.reg = 0x45;
    if (psm & 2) {
        p->ad.dthe.data |= 1;
    } else {
        p->ad.dthe.data &= ~1ULL;
    }
    p->ad.test.reg = 0x48;
    if (ztest != 0) {
        p->ad.test.data = ((unsigned long long)(ztest & 3) << 17) | 0x10000;
    } else {
        p->ad.test.data = 0x30000;
    }
    SYNC();
    return 8;
}

int sceGsSetDefLoadImage(void *image, s16 dbp, s16 dbw, s16 dpsm, s16 x, s16 y, s16 w, s16 h)
{
    GsLoadImage *p = image;
    int qwc = 0;

    switch (dpsm) {
    case 0x00:
    case 0x30:
        qwc = (w * h) >> 2;
        break;
    case 0x01:
    case 0x31:
        qwc = (w * h * 3) >> 4;
        break;
    case 0x02:
    case 0x0A:
    case 0x32:
    case 0x3A:
        qwc = (w * h) >> 3;
        break;
    case 0x13:
    case 0x1B:
        qwc = (w * h) >> 4;
        break;
    case 0x14:
    case 0x24:
    case 0x2C:
        qwc = (w * h) >> 5;
        break;
    default:
        break;
    }
    if (qwc > 0x7FFF) {
        ffxLog("sceGsSetDefLoadImage: the image is too large");
        return 0;
    }
    *(u_long128 *)&p->giftag1 = 0;
    p->giftag1.NLOOP = 4;
    p->giftag1.NREG = 1;
    p->giftag1.REGS0 = 0xE;
    p->bitbltbuf = ((unsigned long long)dbp << 32) | ((unsigned long long)dbw << 48) | ((unsigned long long)dpsm << 56);
    p->bitbltbufaddr = 0x50;
    p->trxpos = ((unsigned long long)x << 32) | ((unsigned long long)y << 48);
    p->trxposaddr = 0x51;
    p->trxreg = ((unsigned long long)w) | ((unsigned long long)h << 32);
    p->trxregaddr = 0x52;
    p->trxdir = 0;
    p->trxdiraddr = 0x53;
    *(u_long128 *)&p->giftag2 = 0;
    p->giftag2.NLOOP = qwc;
    p->giftag2.EOP = 1;
    p->giftag2.FLG = 2;
    SYNC();
    return 6;
}

int sceGsSetDefStoreImage(GsStoreImage *p, s16 sbp, s16 sbw, s16 spsm, s16 x, s16 y, s16 w, s16 h)
{
    *(u_long128 *)&p->gif.giftag = 0;
    p->vifcode[0] = 0;
    p->vifcode[1] = 0x06008000;
    p->vifcode[2] = 0x13000000;
    p->vifcode[3] = 0x50000006;
    p->gif.giftag.NLOOP = 5;
    p->gif.giftag.EOP = 1;
    p->gif.giftag.NREG = 1;
    p->gif.giftag.REGS0 = 0xE;
    p->gif.bitbltbuf.value = ((unsigned long long)sbp) | ((unsigned long long)sbw << 16) | ((unsigned long long)spsm << 24);
    p->gif.bitbltbufaddr = 0x50;
    p->gif.trxpos = ((unsigned long long)x) | ((unsigned long long)y << 16);
    p->gif.trxposaddr = 0x51;
    p->gif.trxreg.value = ((unsigned long long)w) | ((unsigned long long)h << 32);
    p->gif.trxregaddr = 0x52;
    p->gif.finish = 0;
    p->gif.finishaddr = 0x61;
    p->gif.trxdir = 1;
    p->gif.trxdiraddr = 0x53;
    SYNC();
    return 7;
}

/* The original reprograms the video output and reads the revision of the GS */
void sceGsResetGraph(int mode, int interlace, int omode, int ffmode)
{
    GsVideoMode *gp = &sceGsGetGParam()->fields;

    if ((s16)mode == 0 || (s16)mode == 5) {
        if (!ffxRegion->isPal && omode == 3) {
            omode = 2; /* NTSC video mode for 60 Hz regions */
        }
        gp->interlace = interlace;
        gp->omode = omode;
        gp->ffmode = (s16)ffmode != 0;
        gp->version = *(u32 *)EE_ADDR(0x12001000) >> 16 & 0xFF;
        gp->vimode = 0;
        gp->vblank_id = 0;
    }
    ffxGraphics->reset();
}

void sceGsResetPath(void)
{
    ffxHardware(0x10003C10);
}

/* sceGsSyncPath. Every transfer is complete, see hardware.c */
int sceGsSyncPath(int mode, int timeout)
{
    (void)mode, (void)timeout;
    ffxHardware(0x10009000);
    return 0;
}

/* Waits for the next vertical blank and returns the field that begins. */
int sceGsSyncV(int mode)
{
    (void)mode;
    ffxWaitVsync();
    return sceGsGetGParam()->fields.interlace == 1 ? *(u32 *)EE_ADDR(0x12001000) >> 13 & 1 : 1;
}

/* One quadword of data per 128 bits of the packet's image size, which sceGsSetDefLoadImage has put into the second tag */
int sceGsExecLoadImage(void *packet, void *source)
{
    GsLoadImage *p = packet;

    sceDmaSendN(sceDmaGetChan(2), packet, 6);
    sceDmaSendN(sceDmaGetChan(2), source, p->giftag2.NLOOP);
    return 0;
}

int sceGsExecStoreImage(GsStoreImage *p, void *destination)
{
    u64 rect = p->gif.trxreg.value;
    u32 pixels = (u32)(rect & 0xFFF) * (u32)(rect >> 32 & 0xFFF), size;

    switch (p->gif.bitbltbuf.value >> 24 & 0x3F) {
    case 0x00:
    case 0x30:
        size = pixels * 4;
        break;
    case 0x01:
    case 0x31:
        size = pixels * 3;
        break;
    case 0x13:
    case 0x1B:
        size = pixels;
        break;
    case 0x14:
    case 0x24:
    case 0x2C:
        size = pixels / 2;
        break;
    default:
        size = pixels * 2;
        break;
    }
    ffxGraphics->store(p->gif.bitbltbuf.value, p->gif.trxpos, rect, destination, size);
    return 0;
}

int sceGsSwapDBuffDc(SgDBuffDc *base, int side)
{
    const SgDispEnv *env = &base->disp[side & 1];
    FfxDisplay display = { env->pmode, env->smode2.value, env->dispfb.value, env->display, env->bgcolor, ffxWideSwap() };

    ffxFrameCount++;
    ffxGraphics->display(&display);
    if (ffxOptions.probe) {
        ffxSceneTest();
    }
    ffxQuickLoadUpdate();
    ffxDebugMenusTick();
    if (ffxOptions.frames && ffxFrameCount >= ffxOptions.frames) {
        ffxStop("the requested number of frames");
    }
    /* sceGsPutDrawEnv: the tag and as many registers as it counts */
    sceDmaSendN(sceDmaGetChan(2), &base->page[side & 1].tag, (*(u32 *)&base->page[side & 1].tag & 0x7FFF) + 1);
    return 0;
}

/* Only an error screen of overlay 09559 uses this pair */
int sceGsSetDefDBuff(void *buffers, s16 psm, s16 w, s16 h, s16 ztest, s16 zpsm, s16 clear)
{
    (void)buffers, (void)psm, (void)w, (void)h, (void)ztest, (void)zpsm, (void)clear;
    FFX_STUB("sceGsSetDefDBuff", "the error screen of an effect is not shown");
    return 0;
}

int sceGsSwapDBuff(void *buffers, int side)
{
    (void)buffers, (void)side;
    ffxFrameCount++;
    return 0;
}
