/* 09715, 09757: covers the whole picture (512 x 416) with opaque white, then updates the particles. It is called every
 * frame until screen_overlay_wait_end_cb takes it out of the list. */

#include "gs_packet.h"
#include "externs.h"
#include "p8_api.h"

extern Qword g_GsEnvTestEntry;

void screen_overlay_draw_white_flash_cb(void *unused0, void *unused1)
{
    DmaChannel *ch;
    Qword *packet;

    sceGsSyncPath(0, 0);
    ch = sceDmaGetChan(2);

    GS_PACKET_BEGIN(packet, 2);
    GS_PACKET_ADD(packet, SCE_GS_SET_TEST(1, 6, 0, 0, 0, 0, 1, 1), GS_REG_TEST_1);
    GS_PACKET_ADD(packet, SCE_GS_SET_ALPHA(0, 1, 0, 1, 128), GS_REG_ALPHA_1);
    GS_PACKET_SEND(ch);

    packet = GS_PACKET;
    packet->q = 0;
    packet->w[0] = 0x70000004;
    packet++;
    packet->q = 0;
    packet->d[0] = SCE_GIF_SET_TAG(1, 1, 1, 0x46, 0, 3);     /* one sprite, blended */
    packet->d[1] = 0x551;                                    /* RGBAQ, XYZ2, XYZ2 */
    packet++;
    packet->w[0] = 255;
    packet->w[1] = 255;
    packet->w[2] = 255;
    packet->w[3] = 128;
    packet++;
    packet->w[0] = 28664;
    packet->w[1] = 29432;
    packet->w[2] = 0;
    packet->w[3] = 0;
    packet++;
    packet->w[0] = 0x8FF8;
    packet->w[1] = 0x8CF8;
    packet->w[2] = 0;
    packet->w[3] = 0;
    GS_PACKET_SEND(ch);

    GS_PACKET_BEGIN(packet, 1);
    GS_PACKET_ADD(packet, g_GsEnvTestEntry.d[0], GS_REG_TEST_1);
    GS_PACKET_SEND(ch);

    particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf);
}
