/* DMA chains, and the interface in front of VU1: unpacks data into its memory, starts its programs, passes packets to the GIF. */
#include "gs.h"
#include "../platform/platform.h"
#include <string.h>

/* ---- VIF1 ---- */

typedef struct Vif {
    u32 code, need, have;      /* the current command and how many words of data it needs and has */
    u32 direct;                /* words of DIRECT data to come */
    u32 cycle, mask, mode, base, offset, tops, itops, buffer;
    u32 row[4], col[4];
} Vif;

static Vif s_Vif;
static u32 s_Data[256 * 4 + 16];                 /* the largest unpack, or a program of 256 instructions */
static u32 s_Half[4], s_HalfCount;               /* a quadword for the GIF that came in two parts */

enum { UNPACK = 0x60 };

static u32 unpackElements(u32 num, u32 cl, u32 wl)
{
    u32 rest;

    if (wl <= cl) {
        return num;
    }
    rest = num % wl;
    return cl * (num / wl) + (rest > cl ? cl : rest);
}

static u32 unpackWords(u32 code)
{
    u32 cmd = code >> 24, vn = cmd >> 2 & 3, vl = cmd & 3, num = (code >> 16 & 255) ? code >> 16 & 255 : 256;
    u32 cl = s_Vif.cycle & 255, wl = s_Vif.cycle >> 8 & 255;
    u32 bits = vl == 3 ? 16 : (32 >> vl) * (vn + 1);

    return (unpackElements(num, cl, wl ? wl : 256) * bits + 31) / 32;
}

static void unpack(u32 code, const u32 *data)
{
    u32 cmd = code >> 24, vn = cmd >> 2 & 3, vl = cmd & 3, num = (code >> 16 & 255) ? code >> 16 & 255 : 256;
    u32 cl = s_Vif.cycle & 255, wl = s_Vif.cycle >> 8 & 255, masked = cmd >> 4 & 1, isSigned = !(code >> 14 & 1);
    u32 address = (code & 0x3FF) + (code >> 15 & 1 ? s_Vif.tops : 0), cycle = 0, i;
    const u8 *p = (const u8 *)data;

    wl = wl ? wl : 256;
    if (vl == 3 && vn != 3) {
        FFX_STUB("VIF unpack format", "ignored");
        return;
    }
    while (num) {
        u32 *out = (u32 *)(vu1Memory + (address & 0x3FF) * 16);
        u32 v[4] = { 0, 0, 0, 0 };
        int filled = wl > cl && cycle >= cl;      /* filling write: no data for this one */

        if (!filled) {
            if (vl == 3) {
                u32 c = *(const u16 *)p;

                v[0] = (c & 0x1F) << 3;
                v[1] = (c >> 5 & 0x1F) << 3;
                v[2] = (c >> 10 & 0x1F) << 3;
                v[3] = (c >> 15) << 7;
                p += 2;
            } else {
                for (i = 0; i <= vn; i++) {
                    if (vl == 0) {
                        v[i] = *(const u32 *)p;
                        p += 4;
                    } else if (vl == 1) {
                        v[i] = isSigned ? (u32) * (const s16 *)p : *(const u16 *)p;
                        p += 2;
                    } else {
                        v[i] = isSigned ? (u32) * (const s8 *)p : *p;
                        p += 1;
                    }
                }
                if (vn == 0) {
                    v[1] = v[2] = v[3] = v[0];
                } else if (vn == 1) {
                    v[2] = v[0];
                    v[3] = v[1];
                } else if (vn == 2) {      /* w is the beginning of the next element */
                    v[3] = vl == 0 ? *(const u32 *)p : vl == 1 ? (u32) * (const s16 *)p : (u32) * (const s8 *)p;
                }
            }
        }
        for (i = 0; i < 4; i++) {
            u32 what = masked ? s_Vif.mask >> ((cycle > 3 ? 3 : cycle) * 8 + i * 2) & 3 : filled ? 1 : 0;

            if (what == 0) {
                u32 value = v[i];

                if (vl != 3 && s_Vif.mode == 1) {
                    value += s_Vif.row[i];
                } else if (vl != 3 && s_Vif.mode == 2) {
                    value = s_Vif.row[i] += value;
                }
                out[i] = value;
            } else if (what == 1) {
                out[i] = s_Vif.row[i];
            } else if (what == 2) {
                out[i] = s_Vif.col[cycle > 3 ? 3 : cycle];
            }
        }
        address++;
        num--;
        cycle++;
        if (cl >= wl) {
            if (cycle == wl) {      /* skipping write */
                address += cl - wl;
                cycle = 0;
            }
        } else if (cycle == wl) {
            cycle = 0;
        }
    }
}

/* What a program finds in TOP, and the change of the buffer for the next data */
static u32 swapBuffers(void)
{
    u32 top = s_Vif.tops;

    s_Vif.buffer ^= 1;
    s_Vif.tops = s_Vif.base + (s_Vif.buffer ? s_Vif.offset : 0);
    return top;
}

static void execute(void)
{
    u32 code = s_Vif.code, cmd = code >> 24 & 0x7F, imm = code & 0xFFFF;

    if (gsTrace) {
        fprintf(gsTrace, "vif %08X\n", code);
        if (cmd == 0x6C && s_Vif.need <= 80) {
            u32 i;

            for (i = 0; i < s_Vif.need; i++) {
                fprintf(gsTrace, "%s%g", i % 4 ? " " : "\n    ", *(float *)&s_Data[i]);
            }
            fputc('\n', gsTrace);
        }
    }
    switch (cmd) {
    case 0x00:      /* NOP */
    case 0x07:      /* MARK */
    case 0x10:      /* FLUSHE, FLUSH, FLUSHA: everything is complete */
    case 0x11:
    case 0x13:
        break;
    case 0x06:      /* MSKPATH3: transfers on path 3 are complete at once, so there is nothing to hold back */
        break;
    case 0x01:
        s_Vif.cycle = imm;
        break;
    case 0x02:
        s_Vif.offset = imm & 0x3FF;
        s_Vif.buffer = 0;
        s_Vif.tops = s_Vif.base;
        break;
    case 0x03:
        s_Vif.base = imm & 0x3FF;
        break;
    case 0x04:
        s_Vif.itops = imm & 0x3FF;
        break;
    case 0x05:
        s_Vif.mode = imm & 3;
        break;
    case 0x14:
    case 0x15:
        if (!frontModule()) {      /* nobody would draw the result */
            swapBuffers();
            break;
        }
        vu1Start(imm, swapBuffers(), s_Vif.itops);
        break;
    case 0x17:
        if (!frontModule()) {
            swapBuffers();
            break;
        }
        vu1Continue(swapBuffers(), s_Vif.itops);
        break;
    case 0x20:
        s_Vif.mask = s_Data[0];
        break;
    case 0x30:
        memcpy(s_Vif.row, s_Data, 16);
        break;
    case 0x31:
        memcpy(s_Vif.col, s_Data, 16);
        break;
    case 0x4A:
        vu1Load(imm * 8, s_Data, s_Vif.need * 4);
        break;
    default:
        if (cmd >= UNPACK) {
            unpack(code, s_Data);
        } else {
            FFX_STUB("VIF command", "an unknown VIF code is ignored");
        }
        break;
    }
}

/* DIRECT data goes on to the GIF in quadwords */
static void direct(const u32 *words, u32 count)
{
    if (s_HalfCount) {
        while (s_HalfCount < 4 && count) {
            s_Half[s_HalfCount++] = *words++;
            count--;
        }
        if (s_HalfCount < 4) {
            return;
        }
        gifWrite(GIF_PATH2, s_Half, 1);
        s_HalfCount = 0;
    }
    gifWrite(GIF_PATH2, words, count / 4);
    words += count & ~3u;
    for (count &= 3; count; count--) {
        s_Half[s_HalfCount++] = *words++;
    }
}

static void vifWrite(const u32 *words, u32 count)
{
    while (count) {
        u32 n, cmd;

        if (s_Vif.direct) {
            n = s_Vif.direct < count ? s_Vif.direct : count;
            direct(words, n);
            s_Vif.direct -= n;
            words += n;
            count -= n;
            continue;
        }
        if (s_Vif.have < s_Vif.need) {
            n = s_Vif.need - s_Vif.have;
            n = n < count ? n : count;
            memcpy(s_Data + s_Vif.have, words, n * 4);
            s_Vif.have += n;
            words += n;
            count -= n;
            if (s_Vif.have == s_Vif.need) {
                s_Data[s_Vif.need] = 0;
                execute();
                s_Vif.have = s_Vif.need = 0;
            }
            continue;
        }
        s_Vif.code = *words++;
        count--;
        cmd = s_Vif.code >> 24 & 0x7F;
        if (cmd == 0x50 || cmd == 0x51) {
            s_Vif.direct = (s_Vif.code & 0xFFFF ? s_Vif.code & 0xFFFF : 0x10000) * 4;
            s_HalfCount = 0;
            continue;
        }
        if (cmd == 0x4A) {
            n = (s_Vif.code >> 16 & 255 ? s_Vif.code >> 16 & 255 : 256) * 2;
        } else if (cmd >= UNPACK) {
            n = unpackWords(s_Vif.code);
        } else {
            n = cmd == 0x20 ? 1 : cmd == 0x30 || cmd == 0x31 ? 4 : 0;
        }
        s_Vif.need = n;
        s_Vif.have = 0;
        if (!n) {
            execute();
        }
    }
}

void vifReset(void)
{
    memset(&s_Vif, 0, sizeof(s_Vif));
    s_HalfCount = 0;
}

/* ---- DMA ---- */

static void deliver(int channel, const void *data, u32 quadwords)
{
    if (!quadwords) {
        return;
    }
    if (channel == FFX_DMA_VIF1) {
        vifWrite(data, quadwords * 4);
    } else {
        gifWrite(GIF_PATH3, data, quadwords);
    }
}

enum { REFE, CNT, NEXT, REF, REFS, CALL, RET, END };

static void badTag(const u32 *tag, const char *where)
{
    static int count;

    if (count++ < 20) {
        ffxLog("DMA: bad tag %08X %08X in %s", tag[0], tag[1], where);
    }
}

/* Whether a transfer can read there */
static const void *dmaSource(const u32 *tag, u32 quadwords)
{
    u32 address = tag[1];
    const u8 *p;

    if ((address & 0x80000000u) || (address & 0x70000000u) == 0x70000000u) {
        address = (address & 0x3FF0) + 0x70000000u;
        if ((address & 0x3FFF) + quadwords * 16 > 0x4000) {
            badTag(tag, "the scratchpad");
            return 0;
        }
        return ffxHostAddress(address);
    }
    address &= 0x0FFFFFFF;
    if (address < 0x1000 || address + quadwords * 16 > FFX_IMAGE_SIZE) {
        badTag(tag, "a chain");
        return 0;
    }
    p = ffxHostAddress(address);
    return p;
}

static void chain(int channel, const u32 *tag, int tags)
{
    const u32 *stack[2];
    int depth = 0, guard;

    for (guard = 0; guard < 1000000; guard++) {
        u32 quadwords = tag[0] & 0xFFFF, id = tag[0] >> 28 & 7;
        const u32 *data = tag + 4, *next = data + quadwords * 4;

        if (id == REFE || id == REF || id == REFS) {
            next = tag + 4;
            data = quadwords ? dmaSource(tag, quadwords) : tag;
            if (!data) {
                return;
            }
        }
        if (gsTrace) {
            fprintf(gsTrace, "channel %d tag %08X %08X %08X %08X\n", channel, tag[0], tag[1], tag[2], tag[3]);
        }
        if (tags && channel == FFX_DMA_VIF1) {
            vifWrite(tag + 2, 2);
        }
        deliver(channel, data, quadwords);
        switch (id) {
        case REFE:
        case END:
            return;
        case CALL:
            if (depth == 2) {
                badTag(tag, "a chain with too many calls");
                return;
            }
            stack[depth++] = next;
            next = dmaSource(tag, 1);
            break;
        case NEXT:
            next = dmaSource(tag, 1);
            break;
        case RET:
            if (!depth) {
                return;
            }
            next = stack[--depth];
            break;
        }
        if (!next) {
            return;
        }
        tag = next;
    }
    badTag(tag, "an endless chain");
}

void vifDma(const FfxDma *transfer)
{
    if (transfer->chain) {
        chain(transfer->channel, transfer->data, transfer->tags);
    } else {
        deliver(transfer->channel, transfer->data, transfer->quadwords);
    }
}

/* The MFIFO: the chain comes in pieces, and a tag's data may be in the next one. */
void vifFifo(const void *data, u32 quadwords)
{
    static u32 s_Left;
    const u32 *p = data;

    while (quadwords) {
        u32 id, n;

        if (s_Left) {
            n = s_Left < quadwords ? s_Left : quadwords;
            vifWrite(p, n * 4);
            s_Left -= n;
            p += n * 4;
            quadwords -= n;
            continue;
        }
        id = p[0] >> 28 & 7;
        n = p[0] & 0xFFFF;
        if (gsTrace) {
            fprintf(gsTrace, "mfifo tag %08X %08X %08X %08X\n", p[0], p[1], p[2], p[3]);
        }
        vifWrite(p + 2, 2);
        if (id == REF || id == REFS || id == REFE) {
            const u32 *source = n ? dmaSource(p, n) : 0;

            if (source) {
                vifWrite(source, n * 4);
            }
        } else if (id == CNT || id == END || id == NEXT) {      /* NEXT leads to the data that follows in the ring */
            s_Left = n;
        } else {
            badTag(p, "the MFIFO");
        }
        p += 4;
        quadwords--;
    }
}
