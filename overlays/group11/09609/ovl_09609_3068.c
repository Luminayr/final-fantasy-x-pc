#include "gs_primitive.h"
#include "reels_slot.h"

extern void reels_slot_draw_frame_border(s32, s32, s32, s32, s32, s32, s32);

/* The reel turns behind a window: its upper and lower edge fade to black, and the border comes on top. */
void reels_slot_draw_reel_shade(s32 x, s32 y) {
    DmaChannel *ch;
    Qword *packet;
    s32 left, right, top, bottom;

    sceGsSyncPath(0, 0);
    ch = sceDmaGetChan(2);

    packet = GS_PACKET;
    packet->q = 0;
    packet->w[0] = 0x70000000 | 19;
    packet++;
    GS_PRIMITIVE_TAG(packet, SCE_GIF_SET_TAG(1, 1, 0, 0, 0, 1), 0xE); /* address and data */
    GS_PACKET_ADD(packet, SCE_GS_SET_ALPHA(0, 1, 0, 1, 128), GS_REG_ALPHA_1);

    top = GS_SUBPIXEL(GS_PLANE_Y(y));
    /* two strips of four times colour, point */
    GS_PRIMITIVE_TAG(packet, SCE_GIF_SET_TAG(2, 1, 1, GS_PRIM_TRIANGLE_STRIP | GS_PRIM_GOURAUD | GS_PRIM_BLEND, 0, 8), 0x51515151);

    left = GS_SCREEN_X(x);
    right = GS_SCREEN_X(x + REEL_WIDTH);
    bottom = GS_SCREEN_Y(y + 60);
    GS_PRIMITIVE_COLOR(packet, 0, 0, 0, 0x70);
    GS_PRIMITIVE_POINT(packet, left, top);
    GS_PRIMITIVE_COLOR(packet, 0, 0, 0, 0x70);
    GS_PRIMITIVE_POINT(packet, right, top);
    GS_PRIMITIVE_COLOR(packet, 0, 0, 0, 0);
    GS_PRIMITIVE_POINT(packet, left, bottom);
    GS_PRIMITIVE_COLOR(packet, 0, 0, 0, 0);
    GS_PRIMITIVE_POINT(packet, right, bottom);

    top = GS_SCREEN_Y(y + 46);
    bottom = GS_SCREEN_Y(y + 106);
    GS_PRIMITIVE_COLOR(packet, 0, 0, 0, 0);
    GS_PRIMITIVE_POINT(packet, left, top);
    GS_PRIMITIVE_COLOR(packet, 0, 0, 0, 0);
    GS_PRIMITIVE_POINT(packet, right, top);
    GS_PRIMITIVE_COLOR(packet, 0, 0, 0, 0x70);
    GS_PRIMITIVE_POINT(packet, left, bottom);
    GS_PRIMITIVE_COLOR(packet, 0, 0, 0, 0x70);
    GS_PRIMITIVE_POINT(packet, right, bottom);
    GS_PACKET_SEND(ch);

    reels_slot_draw_frame_border(x, y, REEL_WIDTH, REEL_HEIGHT, 0xC0, 0x50, 0x80);
}
