/* Second part of the drawing code of op_2B1E08.c, where the ordering tables and their packets are explained:
 *   op_func_*_free            take a callback out of the four lists that op_ot_draw runs; nothing calls op_func_final_free
 *   op_flash_ot               colors the whole screen, as a packet in the ordering table
 *   op_flash_path3, _forced   the same at once, by DMA to the GIF
 *   op_frame_draw_acc_path3   copies a frame buffer into the place behind the two buffers, for a command of the movie scripts
 *
 * The others draw one sprite, a rectangle from two corners. The packets differ in what they do to the GS registers: the table has
 * registers of its own at its start, so op_flash_ot sets only ALPHA. op_flash_path3 also changes TEST and puts it back,
 * op_frame_draw_acc_path3 puts back five of its nine registers. */
#include "common.h"
#include "ffx/gs_regs.h"
#include "ffx/gs_psm.h"
#include "ffx/gs_prim.h"
#include "ffx/menu_to_ext.h" /* SCE_GIF_SET_TAG */
#include "ffx/dma_channel.h"
#include "ffx/gs_env.h"
#include "vu0.h"
#include "ffx/op_trail.h"
#include "ffx/op_packed_resource.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_work_ext.h"
#include "ffx/op_sif_ext.h"
#include "op_vu0.h"

/* Removes the callback with number id from a bank and closes the gap in the list of active ones. */
void op_func_ot_free(u32 id, s32 bank)
{
    s8 *active;
    int i;

    if (id < OP_TIMED_CAPACITY) {
        int slot = id + bank;

        g_OpTimedCallbacks[slot].fn = 0;
        active = &g_OpTimedActiveIds[bank];
        for (i = 0; i < OP_TIMED_BANK_SIZE; i++) {
            if (active[i] == (s32)id) {
                goto found; /* goto: a break makes gcc move the test to the end of the loop, 30 instructions off; the tail inside the loop 15 */
            }
        }
        return;
    found:
        /* The last round reads one byte behind the bank; the -1 replaces it. */
        for (; i < OP_TIMED_BANK_SIZE; i++) {
            active[i] = active[i + 1];
        }
        active[i - 1] = -1;
    }
}

void op_func_before_ot_free(u32 id)
{
    op_func_ot_free(id, OP_TIMED_BANK_0);
}

void op_func_after_ot3d_free(u32 id)
{
    op_func_ot_free(id, OP_TIMED_BANK_1);
}

void op_func_before_wot_free(u32 id)
{
    op_func_ot_free(id, OP_TIMED_BANK_2);
}

void op_func_final_free(u32 id)
{
    op_func_ot_free(id, OP_TIMED_BANK_3);
}

/* A blended rectangle over the whole screen, for an ordering table. */
typedef struct OpFlashPacket {
    /* 0x00 */ u64 dma[2]; /* OpChain10; no pointers here, the offsets are fixed */
    /* 0x10 */ GifTagWords gif;
    /* 0x20 */ GsAlphaBytes alpha;
    /* 0x30 */ u_long128 rgba;
    /* 0x40 */ u_long128 xyz0;
    /* 0x50 */ u_long128 xyz1;
} OpFlashPacket;

/* The same sent at once: it switches the depth test off and restores TEST at the end. */
typedef struct OpFlashPath3Packet {
    /* 0x00 */ u64 dmaTag;
    /* 0x08 */ u64 dmaPad;
    /* 0x10 */ GifTagWords gif;
    /* 0x20 */ GsAlphaBytes alpha;
    /* 0x30 */ GsAdPacket test;
    /* 0x40 */ u_long128 rgba;
    /* 0x50 */ u_long128 xyz0;
    /* 0x60 */ u_long128 xyz1;
    /* 0x70 */ u_long128 restoreTest;
} OpFlashPath3Packet;

/* The FST bit has no effect without a texture. */
#define FLASH_PRIM (GS_PRIM_SPRITE | GS_PRIM_BLEND | GS_PRIM_UV)
#define FLASH_REGS GIF_REGS4(GIF_REG_AD, GIF_REG_RGBAQ, GIF_REG_XYZF2, GIF_REG_XYZF2)

/* The two corners for XYZF2, x and y in 1/16 pixel: 1792 and 2304, a square of 512 pixels around the middle 2048, which covers the
 * whole picture. z = 0xFFFFFFFE, fog 0. */
#define FLASH_CORNER0 U128(00000000FFFFFFFE, 0000700000007000)
#define FLASH_CORNER1 U128(00000000FFFFFFFE, 0000900000009000)

enum { FLASH_BUCKET = 0x17, FLASH_SCRATCH_SIZE = 0x100 };

/* Colors the whole screen: writes the packet into buffer, adds it to the ordering table after the ppp callbacks and
 * returns the end of the packet. blend and fix are the two bytes of ALPHA_1. */
void *op_flash_ot(u8 *buffer, u32 color, u8 blend, u8 fix)
{
    OpFlashPacket *packet = (OpFlashPacket *)buffer;
    u64 tag = SCE_GIF_SET_TAG(1, 1, 1, FLASH_PRIM, 0, 4);

    u64 registers = FLASH_REGS;

    packet->gif.tag = tag;
    packet->gif.registers = registers;
    MMI_SQ_ZERO(0x20, packet); /* alpha */
    packet->alpha.blend = blend;
    packet->alpha.fix = fix;
    packet->alpha.reg = GS_REG_ALPHA_1;
    op_store_rgba_words(&packet->rgba, color);
    packet->xyz0 = FLASH_CORNER0;
    packet->xyz1 = FLASH_CORNER1;
    op_packet_add_ot_after_ppp((OpChain10 *)packet->dma, sizeof(*packet) / sizeof(Qword), FLASH_BUCKET, 0);
    return packet + 1;
}

/* The packet of op_flash_path3. blend and fix, the two bytes of ALPHA, are s16 because the bytes ask for it: with int parameters gcc gives
 * op_flash_path3 other registers. */
static inline void opFlashFillPacket(OpFlashPath3Packet *packet, s32 color, s16 blend, s16 fix)
{
    GsEnvPacket *env = &g_GsEnvInitPacket;

    packet->dmaTag = DMA_TAG_END(sizeof(*packet) / sizeof(Qword) - 1);
    packet->gif.tag = SCE_GIF_SET_TAG(1, 1, 1, FLASH_PRIM, 0, 6);
    packet->gif.registers = GIF_REG_AD | (FLASH_REGS << 4) | (GIF_REG_AD << 20); /* one A+D more at each end */
    MMI_SQ_ZERO(0x20, packet); /* alpha */
    packet->alpha.reg = GS_REG_ALPHA_1;
    packet->test.data = SCE_GS_SET_TEST(1, 6, 0, 0, 0, 0, 1, 1); /* alpha > 0, any depth */
    packet->test.reg = GS_REG_TEST_1;
    packet->alpha.blend = blend;
    packet->alpha.fix = fix;
    MMI_EXPAND_U8X4_SQ(packet, 0x40, color); /* rgba */
    packet->xyz0 = FLASH_CORNER0;
    packet->xyz1 = FLASH_CORNER1;
    packet->restoreTest = env->test.quad;
}

/* The same at once, over PATH3. */
void op_flash_path3(s32 color, s32 blend, s32 fix)
{
    u8 blendByte = blend;
    u8 fixByte = fix;
    OpFlashPath3Packet *packet = (OpFlashPath3Packet *)op_spr_alloc(FLASH_SCRATCH_SIZE);

    opFlashFillPacket(packet, color, blendByte, fixByte);
    sceGsSyncPath(0, 0);
    sceDmaSend(g_OpDmaGif, DMA_SCRATCHPAD_CHAIN(packet));
    sceGsSyncPath(0, 0);
    op_spr_free(FLASH_SCRATCH_SIZE);
}

/* Sets the GS registers of the frame first. */
void op_flash_path3_forced(u32 color, u8 blend, u8 fix)
{
    op_gs1_transfer();
    op_flash_path3(color, blend, fix);
}

/* Packet of op_frame_draw_acc_path3: nine registers, one sprite, five registers as they were. */
typedef struct OpFrameDrawPacket {
    /* 0x000 */ u64 dmaTag;
    /* 0x008 */ u64 dmaPad;
    /* 0x010 */ GifTagWords setupGif;
    /* 0x020 */ GsAdPacket texflush;
    /* 0x030 */ GsAdPacket clamp;
    /* 0x040 */ GsAdPacket test;
    /* 0x050 */ GsAdPacket frame;
    /* 0x060 */ GsAdPacket tex0;
    /* 0x070 */ GsAdPacket texa;
    /* 0x080 */ struct { u32 abcd, fix, reg, pad; } alpha;
    /* 0x090 */ GsAdPacket tex1;
    /* 0x0A0 */ GsAdPacket scissor;
    /* 0x0B0 */ GifTagWords spriteGif;
    /* 0x0C0 */ struct { u32 s, t; float q; u32 pad; } st0; /* s = t = 0 */
    /* 0x0D0 */ u_long128 rgba;
    /* 0x0E0 */ struct { u32 x, y, z, f; } xyz0;
    /* 0x0F0 */ struct { float s, t, q; u32 pad; } st1;
    /* 0x100 */ struct { u32 x, y, z, f; } xyz1;
    /* 0x110 */ GifTagWords restoreGif;
    /* 0x120 */ u_long128 restoreTest;
    /* 0x130 */ u_long128 restoreFrame;
    /* 0x140 */ u_long128 restoreTex1;
    /* 0x150 */ u_long128 restoreScissor;
    /* 0x160 */ u_long128 restoreTexa;
} OpFrameDrawPacket;

/* The corners of the picture. The GS coordinates count 1/16 pixel, the middle of the picture is at 2048, 2048. */
enum {
    PICTURE_LEFT = (2048 - OP_FRAME_WIDTH / 2) * 16,
    PICTURE_TOP = (2048 - OP_FRAME_HEIGHT / 2) * 16,
    PICTURE_RIGHT = (2048 + OP_FRAME_WIDTH / 2) * 16,
    PICTURE_BOTTOM = (2048 + OP_FRAME_HEIGHT / 2) * 16
};

/* Draws a frame buffer (the one in use, or the other one) into the copy behind the two buffers. A script command of the movie library
 * calls it. */
void op_frame_draw_acc_path3(int otherBuffer)
{
    OpFrameDrawPacket packet;
    GsEnvPacket *env;
    u16 frameBase;

    op_gs1_transfer();

    /* the source: the buffer that is drawn now, or the other one */
    env = &g_GsEnvInitPacket;
    frameBase = env->frame.ad.data & GS_FRAME_FBP_MASK;
    if (otherBuffer == 0) {
        if (frameBase != 0) {
            frameBase = OP_FRAME_BLOCKS;
        }
    } else {
        if (frameBase == 0) {
            frameBase = OP_FRAME_BLOCKS;
        } else {
            frameBase = 0;
        }
    }

    /* the target is the frame buffer for now, the source a texture without filter */
    packet.setupGif.tag = SCE_GIF_SET_TAG(1, 0, 0, 0, 0, 9);
    packet.setupGif.registers = GIF_REGS_AD(10); /* one more than the tag uses */
    packet.texflush.data = 0ULL;
    packet.texflush.reg = GS_REG_TEXFLUSH;
    packet.clamp.data = SCE_GS_SET_CLAMP(1, 1, 0, 0, 0, 0);
    packet.clamp.reg = GS_REG_CLAMP_1;
    packet.test.data = SCE_GS_SET_TEST(1, 1, 0, 0, 0, 0, 1, 1); /* everything passes */
    packet.test.reg = GS_REG_TEST_1;
    packet.frame.data = SCE_GS_SET_FRAME(OP_FRAME_COPY_BASE / GS_BLOCKS_PER_PAGE, 8, SCE_GS_PSMCT16S, 1);
    packet.frame.reg = GS_REG_FRAME_1;
    packet.tex0.data = SCE_GS_SET_TEX0(0, 8, SCE_GS_PSMCT24, 9, 9, 0, 0, 0, 0, 0, 0, 0) | frameBase;
    packet.tex0.reg = GS_REG_TEX0_1;
    packet.texa.data = SCE_GS_SET_TEXA(0x80, 0, 0); /* alpha of all texels: 1 */
    packet.texa.reg = GS_REG_TEXA;
    packet.alpha.abcd = SCE_GS_SET_ALPHA(0, 1, 0, 1, 0); /* source over destination */
    packet.alpha.fix = 0;
    packet.alpha.reg = GS_REG_ALPHA_1;
    packet.tex1.data = SCE_GS_SET_TEX1(1, 0, 0, 0, 0, 0, 0); /* no filter */
    packet.tex1.reg = GS_REG_TEX1_1;
    packet.scissor.data = SCE_GS_SET_SCISSOR(0, OP_FRAME_WIDTH - 1, 0, OP_FRAME_HEIGHT - 1);
    packet.scissor.reg = GS_REG_SCISSOR_1;

    /* one sprite over the whole picture; the texture is 512 lines high, the picture not */
    packet.spriteGif.tag = SCE_GIF_SET_TAG(1, 0, 1, OP_SPRITE_PRIM, 0, 5);
    packet.spriteGif.registers = OP_SPRITE_REGS;
    packet.st0.s = 0;
    packet.st0.t = 0;
    packet.st0.q = 1.0f;
    packet.st1.s = 1.0f;
    packet.st1.t = (float)OP_FRAME_HEIGHT / 512.0f;
    packet.st1.q = 1.0f;
    packet.xyz0.x = PICTURE_LEFT;
    packet.xyz0.y = PICTURE_TOP;
    packet.xyz0.z = 1;
    packet.xyz0.f = 0;
    packet.xyz1.x = PICTURE_RIGHT;
    packet.xyz1.y = PICTURE_BOTTOM;
    packet.xyz1.z = 1;
    packet.xyz1.f = 0;
    op_store_rgba_words(&packet.rgba, 0x80808080); /* 0x80 is the factor 1 */

    /* the registers as op_gs1_init has set them */
    packet.restoreGif.registers = GIF_REGS_AD(10);
    packet.restoreGif.tag = SCE_GIF_SET_TAG(1, 1, 0, 0, 0, 5);
    packet.restoreFrame = env->frame.quad;
    packet.restoreTest = env->test.quad;
    packet.restoreTex1 = env->tex1.quad;
    packet.restoreScissor = env->scissor.quad;
    packet.restoreTexa = env->texa.quad;

    packet.dmaTag = DMA_TAG_END(sizeof(packet) / sizeof(Qword) - 1);
    packet.dmaPad = 0ULL;
    sceGsSyncPath(0, 0);
    FlushCache(0);
    sceDmaSend(g_OpDmaGif, &packet);
    sceGsSyncPath(0, 0);
}
