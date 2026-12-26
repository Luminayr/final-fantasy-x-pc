/* Shared: the two scratchpad packets of the debug lines and their way to the GIF. */
#include "common.h"
#include "ffx/dma_channel.h"
#include "debug_line_packet.h"

#include "ovl_resident.h"

void effect_gif_dma_send_scratchpad(void *p)
{
    while (sceGsSyncPath(1, 0) & 0x10) {}
    sceDmaSync(DMA_GIF_CHANNEL, 0, 0);
    sceDmaSend(DMA_GIF_CHANNEL, DMA_SCRATCHPAD_CHAIN(p));
}

void effect_debug_line_pkt_alloc(void)
{
    g_debug_line_pkts[0] = op_spr_alloc(sizeof(DebugLinePacket));
    g_debug_line_pkts[1] = op_spr_alloc(sizeof(DebugLinePacket));
}

void effect_debug_line_pkt_free(void)
{
    op_spr_free(sizeof(DebugLinePacket));
    op_spr_free(sizeof(DebugLinePacket));
}
