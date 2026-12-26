/* Debug aid of 09574 and 09575 (Blaster): sends a packet from the scratchpad to the GIF, and the scratchpad memory
 * for the packets of the lines. */
#include "common.h"
#include "ffx/dma_channel.h"

#include "ovl_resident.h"
#include "debug_line_packet.h"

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
