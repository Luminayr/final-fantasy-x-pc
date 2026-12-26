/* Overlay 09437: Blitz Ace, copies the picture in a 16 bit format and stores it in g_framebuffer_save_buf. */
#include "ffx/gs_env.h"
#include "common.h"
#include "ffx/gs_regs.h"
#include "ffx/dma_channel.h"
#include "ffx/gs_image.h"

#include "ovl_resident.h"
#include "externs.h"

extern u8 *g_framebuffer_save_buf;


void effect_framebuffer_capture(void) {
    GsStoreImage image;
    s32 frameCount;
    DmaChannel *channel;
    Qword *packet;

    sceGsSyncPath(0, 0);
    channel = sceDmaGetChan(2);

    packet = (Qword *)EE_ADDR(0x70000000);
    packet->ul128 = 0;
    packet->ui32[0] = DMA_TAG_END(12);
    packet++;

    Sg_GetDBuffDC(&frameCount);
    {
        s32 frame = frameCount;
        s32 tbp;

        packet->ul128 = 0;
        /* one sprite, 512 x 416, drawn to block 0x1A00 as PSMCT16S; its texture is one of the two frame buffers */
        packet->ul64[0] = 0xB08B400000008001ULL;
        packet->ul64[1] = 0x0EEE535136EEULL;
        packet++;

        packet->ul64[0] = 0x0A0800D0ULL;
        packet->ul64[1] = GS_REG_FRAME_1;
        packet++;

        packet->ul64[0] = 0x0003000DULL;
        packet->ul64[1] = GS_REG_TEST_1;
        packet++;

        if (frame & 1) {
            tbp = 0;
        } else {
            tbp = 0xD00;
        }
        packet->ul64[0] = (u64)(tbp | (8 << 14) | (9 << 26)) | ((u64)9 << 30);
        packet++;
    }

    packet->ui32[0] = 0;
    packet->ui32[1] = 0;
    packet++;

    packet->ui32[0] = 0x80;
    packet->ui32[1] = 0x80;
    packet->ui32[2] = 0x80;
    packet->ui32[3] = 0x80;
    packet++;

    packet->ui32[0] = 0x6FF8;
    packet->ui32[1] = 0x72F8;
    packet->ui32[2] = 0;
    packet->ui32[3] = 0;
    packet++;

    packet->ui32[0] = 0x2000;
    packet->ui32[1] = 0x1A00;
    packet++;

    packet->ui32[0] = 0x8FF8;
    packet->ui32[1] = 0x8CF8;
    packet->ui32[2] = 0;
    packet->ui32[3] = 0;
    packet++;

    packet->ul64[0] = 0;
    packet->ul64[1] = GS_REG_TEXFLUSH;
    packet++;

    /* FRAME and TEST as usual again */
    packet->ul64[0] = g_GsEnvInitPacket.frame.ad.data;
    packet->ul64[1] = GS_REG_FRAME_1;
    packet++;

    packet->ul64[0] = g_GsEnvInitPacket.test.ad.data;
    packet->ul64[1] = GS_REG_TEST_1;

    sceDmaSend(channel, (void *)0xF0000000U);
    sceGsSyncPath(0, 0);
    /* from there to the main memory */
    sceGsSetDefStoreImage(&image, 0x1A00, 8, 10, 0, 0, 0x200, 0x1A0);
    FlushCache(0);
    sceGsExecStoreImage(&image, g_framebuffer_save_buf);
    sceGsSyncPath(0, 0);
}
