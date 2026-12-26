/* Overlay 09609: Wakka's Reels, draws one reel: four symbols, cut off at the window of the reel, and the shade over
 * them. */
#include "common.h"

#include "p8_math.h"
#include "externs.h"
#include "reels_slot.h"
#include "gs_packet.h"


extern void reels_slot_draw_reel_shade(s32, s32);

void reels_slot_draw_reel(Reel *reel, s32 x, s32 y) {
    DmaChannel *ch;
    Qword *packet;
    s32 x0, x1, y0, y1;
    s32 index, symbolY, i;
    ReelStrip *strip;
    u8 *symbols;

    sceGsSyncPath(0, 0);
    ch = sceDmaGetChan(2);

    packet = GS_PACKET;
    x0 = x;
    x1 = x + REEL_WIDTH;
    y0 = y;
    y1 = y + REEL_HEIGHT;
    if (x0 > 0x200) {
        x0 = 0;
        x1 = 0x200;
    } else {
        if (x0 < 0) x0 = 0;
        if (x1 > 0x200) x1 = 0x200;
    }

    if (y0 > 0x1A0) {
        y0 = 0;
        y1 = 0x1A0;
    } else {
        if (y0 < 0) y0 = 0;
        if (y1 > 0x1A0) y1 = 0x1A0;
    }

    /* GS_PACKET_BEGIN(packet, 1), but packet is set above, before the clipping. */
    packet->q = 0;
    packet->w[0] = DMA_TAG_END(2);
    packet++;
    packet->q = 0;
    packet->d[0] = SCE_GIF_SET_TAG(1, 1, 0, 0, 0, 1);
    packet->d[1] = GIF_REG_AD;
    packet++;
    GS_PACKET_ADD(packet, SCE_GS_SET_SCISSOR(x0, x1, y0, y1), GS_REG_SCISSOR_1);
    GS_PACKET_SEND(ch);

    index = reel->pos >> 16;
    symbolY = (y << 4) - (((reel->pos & 0xFFFF) * REEL_SYMBOL_HEIGHT) >> 12);
    strip = reel->strip;
    symbols = strip->symbols;

    reel->pulse_phase++;
    if (reel->pulse_phase > 3) {
        reel->pulse_phase = -3;
    }

    for (i = 0; i < 4; i++) {
        s32 symbol = symbols[index];
        s32 gray;
        if (symbol == 10) {
            gray = reel->pulse_phase;
            if (gray < 0) gray = -gray;
            gray = fade_level(0x80, 0xF0, gray, 3);
        } else {
            gray = 0x80;
        }
        reels_slot_draw_symbol(symbol, x, symbolY, REEL_WIDTH, REEL_SYMBOL_HEIGHT, gray, 0x80);
        index++;
        if (index >= strip->count) {
            index = 0;
        }
        symbolY += REEL_SYMBOL_HEIGHT * 16;
    }

    sceGsSyncPath(0, 0);
    ch = sceDmaGetChan(2);

    GS_PACKET_BEGIN(packet, 1);
    GS_PACKET_ADD(packet, g_GsEnvInitPacket[10], GS_REG_SCISSOR_1);
    GS_PACKET_SEND(ch);

    reels_slot_draw_reel_shade(x, y);
}
