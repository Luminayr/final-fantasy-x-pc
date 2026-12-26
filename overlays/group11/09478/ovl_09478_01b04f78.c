#include "gs_packet.h"

void effect_gs_set_test_greater_zbuf_clamp(void)
{
    DmaChannel *channel;
    Qword *packet;

    channel = sceDmaGetChan(2);
    GS_PACKET_BEGIN(packet, 4);
    GS_PACKET_ADD(packet, SCE_GS_SET_TEST(1, 6, 0, 0, 0, 0, 1, 3), GS_REG_TEST_1);
    GS_PACKET_ADD(packet, SCE_GS_SET_TEX1(1, 0, 1, 0, 0, 0, 0), GS_REG_TEX1_1);
    GS_PACKET_ADD(packet, SCE_GS_SET_ZBUF(0x108, 0x31, 0), GS_REG_ZBUF_1);
    GS_PACKET_ADD(packet, SCE_GS_SET_CLAMP(1, 1, 0, 0, 0, 0), GS_REG_CLAMP_1);
    GS_PACKET_SEND(channel);
}
