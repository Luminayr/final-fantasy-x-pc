#include "gs_packet.h"

extern u64 g_GsEnvInitPacket[];

void effect_gs_restore_test_zbuf(void) {
    DmaChannel *channel;
    Qword *packet;

    channel = sceDmaGetChan(2);

    GS_PACKET_BEGIN(packet, 2);
    GS_PACKET_ADD(packet, g_GsEnvInitPacket[GS_ENV_TEST], GS_REG_TEST_1);
    GS_PACKET_ADD(packet, g_GsEnvInitPacket[GS_ENV_ZBUF], GS_REG_ZBUF_1);
    GS_PACKET_SEND(channel);
}
