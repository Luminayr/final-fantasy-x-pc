#include "gs_packet.h"
#include "p8_api.h"

void effect_gs_restore_zbuf_clamp_fog(void)
{
    s32 fogParams[4];
    s32 fogColor[4];
    DmaChannel *channel;
    Qword *packet;

    effect_get_fog_params(fogParams, fogColor);
    sceGsSyncPath(0, 0);
    channel = sceDmaGetChan(2);
    GS_PACKET_BEGIN(packet, 3);
    GS_PACKET_ADD(packet, SCE_GS_SET_ZBUF(0x108, 0x31, 0), GS_REG_ZBUF_1);
    GS_PACKET_ADD(packet, SCE_GS_SET_CLAMP(1, 1, 0, 0, 0, 0), GS_REG_CLAMP_1);
    GS_PACKET_ADD(packet, SCE_GS_SET_FOGCOL(fogColor[0], fogColor[1], fogColor[2]), GS_REG_FOGCOL);
    GS_PACKET_SEND(channel);
}
