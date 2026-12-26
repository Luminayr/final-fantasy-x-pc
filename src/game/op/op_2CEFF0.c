/* tu_333 0x2ceff0-0x2d0af0: low; ~op (config/tu_map.tsv) */
/* Brings textures and palettes of OEF2 files into GS memory.
 *
 * The way of a texture:
 * 1. An effect asks for it with op_oef2_tex_cue, op_oef2_clut_cue or, for a range of a file, op_oef2_tex_clut_cue_multi. mask is one bit
 *    for each user, so that a user can ask whether his are done (op_oef2_tex_clut_cue_check) and take them out again.
 * 2. The request goes to one of two places, as g_OpTexVdispLoadTrigger says:
 *      g_OpOef2CueRing          the queue: every entry is sent once
 *      g_OpOef2TexClutOvlSet    the resident set, up to 64 entries that stay and are sent in every frame. A new entry removes
 *                               those of the same users that it overlaps in GS memory.
 * 3. Before the scripts draw, op_effect_run_after (op_2B1720.c), or the Sphere Grid, sends about 1 MB of the queue with
 *    op_oef2_tex_clut_cue_loop and the whole set with op_oef2_tex_clut_ovl_trans. op_oef2_tex_clut_cue_trans sends the whole queue.
 * 4. op_oef2_texture_load and op_oef2_clut_load do the upload.
 * op_ot_draw also sends the textures that all effects share and those of the handle pool.
 *
 * An upload as sceGsSetDefLoadImage makes it, six quadwords (GsLoadImage) and the pixels:
 *   0 GIF tag   1 BITBLTBUF: address, width, format   2 TRXPOS: place   3 TRXREG: size   4 TRXDIR: starts it
 *   5 GIF tag of the pixels, NLOOP is their number of quadwords
 * Where several uploads go in one DMA chain, each has these registers in a CNT packet, and a REF tag leads to the pixels.
 *
 * Units: addresses are blocks of 256 bytes. bufferWidth, x and y of an Oef2Texture count 16 pixels, the GS wants the width of a
 * buffer in 64.
 *
 * The other functions upload TIM2 pictures, read GS memory back, move the address of a texture, draw a texture into another place of GS
 * memory, and describe the frame buffer as a texture. Nothing calls op_tim2_upload, op_oef2_tex_pos_replace, op_oef2_clut_change,
 * op_texinfo_copy and op_clutinfo_copy. */
#include "common.h"
#include "ffx/gs_regs.h"
#include "ffx/gs_psm.h"
#include "ffx/gs_prim.h"
#include "ffx/menu_to_ext.h" /* SCE_GIF_SET_TAG, SCE_GS_SET_* */
#include "ffx/dma_channel.h"
#include "ffx/disc_ptr.h"
#include "ffx/gs_image.h"
#include "ffx/oef2_range.h"
#include "ffx/gs_env.h"
#include "ffx/atel_actor_table.h"
#include "ffx/yi_image.h"
#include "vu0.h"
#include "ffx/op_trail.h"
#include "ffx/op_packed_resource.h"
#include "ffx/platform_cd.h"
#include "ffx/particle_work_ext.h"
#include "ffx/globals.h"
#include "op_vu0.h"
extern u64 g_GsEnvFrameEntry;

extern GsStoreImage g_OpGsStoreImage;
extern GsLoadImage g_OpGsLoadImage;

/* Uploads of more than 0x3FFFF texels go in strips. A strip of 8-bit texels has as many blocks as it has columns. */
enum {
    IMAGE_MAX_TEXELS = 0x3FFFF,
    STRIP_LINES = 256
};

/* Empties the queue and the resident set. */
void op_oef2_tex_clut_init(void)
{
    int i;

    for (i = 0; i < OEF2_QUEUE_CAPACITY; i++) {
        g_OpOef2CueRing.masks[i] = 0;
        g_OpOef2CueRing.textures[i] = 0;
        g_OpOef2CueRing.palettes[i] = 0;
        g_OpOef2TexClutOvlSet.masks[i] = 0;
    }
    g_OpOef2TexClutOvlSet.limit = 0;
    g_OpOef2CueRing.head = 0;
    g_OpOef2CueRing.count = 0;
}

/* A command of the effect scripts: uploads src to the place that the operands (an OpImageTransfer) name. */
void op_gs_loadImage(const s16 *operands, u8 *src)
{
    const OpImageTransfer *image = (const OpImageTransfer *)operands;
    u16 base;
    u16 width;
    int i;
    u16 lines;

    if (image->width * image->height <= IMAGE_MAX_TEXELS) {
        sceGsSetDefLoadImage(&g_OpGsLoadImage, image->base, image->bufferWidth, image->format, image->x, image->y, image->width, image->height);
        FlushCache(0);
        sceGsSyncPath(0, 0);
        sceGsExecLoadImage(&g_OpGsLoadImage, src);
        sceGsSyncPath(0, 0);
        return;
    }
    base = image->base;
    width = image->width;
    /* DEBT(TYPE): a constant in a u16 that is cast to s16 at its use; as s16 14 instructions off */
    lines = STRIP_LINES;
    for (i = 0; i < image->height; i += STRIP_LINES) {
        sceGsSetDefLoadImage(&g_OpGsLoadImage, base, image->bufferWidth, image->format, image->x, 0, image->width,
                      (s16)lines);
        FlushCache(0);
        sceGsSyncPath(0, 0);
        sceGsExecLoadImage(&g_OpGsLoadImage, src);
        src += width * STRIP_LINES;
        sceGsSyncPath(0, 0);
        base += width;
    }
}

/* The way back: reads a rectangle of GS memory into destination. */
void op_gs_store(const OpImageTransfer *image, u_long128 *destination)
{
    sceGsSetDefStoreImage(&g_OpGsStoreImage, image->base, image->bufferWidth, image->format, image->x, image->y, image->width, image->height);
    sceGsSyncPath(0, 0);
    FlushCache(0);
    sceGsExecStoreImage(&g_OpGsStoreImage, destination);
    sceGsSyncPath(0, 0);
    FlushCache(0);
}

typedef struct OpTim2 {
    Tim2FileHeader fileHdr;
    Tim2Pic pic;
    u8 data[1];
} OpTim2;

/* The last reserved byte of the file header: the picture has its place in gsRegs. */
#define TIM2_HAS_PLACE(tim2) ((tim2)->fileHdr.reserved[7])
enum { TIM2_HAS_PLACEMENT = 0x6F }; /* the value of this byte; op_tim2_upload_packet takes any but 0 */

extern u8 g_OpTim2PsmTable[]; /* GS pixel format for each image and palette type of TIM2 */

/* Uploads the first picture of a TIM2 file and its palette to the addresses in the TEX0 value of the file. The mark
 * in the file header tells op_tim2_upload_packet that bufferWidth, x and y are valid. */
void op_tim2_upload(OpTim2 *tim2)
{
    GsLoadImage imageLoad __attribute__((aligned(16)));
    GsLoadImage clutLoad __attribute__((aligned(16)));
    Tim2Pic *pic = &tim2->pic;
    u8 *data;
    int bw;

    if (pic->imageSize != 0) {
        int psm = g_OpTim2PsmTable[pic->imageType];
        int tbp = pic->gsTex0.parts.low & GS_BLOCK_MASK;

        TIM2_HAS_PLACE(tim2) = TIM2_HAS_PLACEMENT;
        bw = pic->gsRegs.place.bufferWidth;
        sceGsSetDefLoadImage(&imageLoad, tbp, bw / 4, psm,
                      pic->gsRegs.place.x << 4, pic->gsRegs.place.y << 4, pic->width, pic->height);
        data = tim2->data;
        sceGsSyncPath(0, 0);
        FlushCache(0);
        sceGsExecLoadImage(&imageLoad, data);
    }
    if (pic->clutSize != 0) {
        sceGsSetDefLoadImage(&clutLoad, (pic->gsTex0.parts.high >> GS_TEX0_CBP_SHIFT) & GS_BLOCK_MASK, 1, g_OpTim2PsmTable[pic->clutType],
                      0, 0, 0x10, pic->clutSize / 64);
        sceGsSyncPath(0, 0);
        FlushCache(0);
        /* Bug of the original: data is not set when the picture has a palette and no image. */
        sceGsExecLoadImage(&clutLoad, data + pic->imageSize);
    }
}

void op_texflush(void);

/* Each 16x16 palette reuses the template BITBLTBUF and IMAGE tag. */
typedef struct OpClutTransfer {
    DmaTag count;
    GifTagWords gif;
    union {
        u_long128 quad;
        struct {
            u32 source;
            u16 destination;
        } bitblt;
    } buffer;
    Qword image;
    DmaTag reference;
} OpClutTransfer;

enum {
    CLUT_BLOCKS = 4,       /* a palette of 16 x 16 colors in GS memory */
    CLUT_BYTES = 0x400,
    CLUT_UPLOAD_MAX = 16,
    CLUT_SCRATCH_SIZE = 0x800
};

/* Uploads up to 16 palettes of 16 x 16 colors, one behind the other from block firstBase on, with one DMA chain in the scratchpad: the
 * registers of the first palette, then for each palette its BITBLTBUF and a reference to its colors. */
void op_clut_dma_upload(u8 *palettes, int paletteCount, int firstBase, int flushTextures)
{
    u16 base = firstBase;
    /* DEBT(PADDING): the original frame has 0xC0 unused bytes, the size of the two requests of op_tim2_upload; without them 25 instructions off */
    GsLoadImage unusedImageLoad __attribute__((aligned(16)));
    GsLoadImage unusedClutLoad __attribute__((aligned(16)));
    Qword *chain;
    OpClutTransfer *transfer;
    u32 word;
    int i;

    if (paletteCount <= CLUT_UPLOAD_MAX) {
        chain = op_spr_alloc(CLUT_SCRATCH_SIZE);
        /* quadwords 0 to 5: the upload of the first palette, 16: a REF tag for its registers */
        sceGsSetDefLoadImage(chain, base, 1, SCE_GS_PSMCT32, 0, 0, 0x10, 0x10);
        transfer = (OpClutTransfer *)&chain[16];

        word = DMA_TAG_REF(5);
        transfer->count.tag = word;
        word = 0x80000000; /* adds bit 31 as DMA_SCRATCHPAD_ADDR does */
        word = DISC_ADDR(chain) - word;
        transfer->count.address = word;
        transfer = (OpClutTransfer *)&chain[17];

        sceGsSyncPath(0, 0);

        /* from 17 on: for each palette its address, the GIF tag of the pixels and a REF tag for them */
        for (i = 0; i < paletteCount; i++) {
            u_long128 bitblt;

            MMI_SQ_ZERO(0, transfer);
            word = DMA_TAG_CNT(3);
            transfer->count.tag = word;
            bitblt = chain[1].ul128;
            transfer->gif.tag = SCE_GIF_SET_TAG(1, 1, 0, 0, 0, 1);
            transfer->buffer.quad = bitblt;
            transfer->gif.registers = 0xE; /* A+D */
            transfer->buffer.bitblt.destination = base;
            transfer->image.ul128 = chain[5].ul128;
            DMA_PACKET_TAG(transfer, offsetof(OpClutTransfer, reference), reference, word, DMA_TAG_REF(CLUT_BYTES / 16));
            transfer->reference.address = DISC_ADDR(palettes);
            base += CLUT_BLOCKS;
            palettes += CLUT_BYTES;
            transfer++;
        }
        MMI_SQ_ZERO(0, transfer);
        transfer->count.tag = DMA_TAG_END(0);
        dmaWaitGif();
        OP_GIF_DMA_KICK(chain);
        if (flushTextures != 0) {
            sceGsSyncPath(0, 0);
            op_texflush();
        }
        op_spr_free(CLUT_SCRATCH_SIZE);
    }
}

extern char g_OpOef2TextureLoadErrMsg[];
extern char g_OpTexcuevDumpLabel[];
extern char g_OpTexcuevDumpLabel10[];
extern char g_OpTexcuevDumpLabel110[];
extern char g_OpTexcuevDumpLabel150[];
extern char g_OpAllRegDumpLabel[];

/* Uploads a texture. One without data is a fatal error: the resident set and the CPU registers are printed first. */
void op_oef2_texture_load(Oef2Texture *tex, int flushTextures)
{
    u_long128 request[6];
    int x;
    int y;
    int height;
    u16 tbp;
    int bufferWidth;
    int width;

    if (tex->data == 0) {
        /* the CPU registers go to the scratchpad and from there to the screen */
        u32 *dump = (u32 *)EE_ADDR(0x70003F00);
        MIPS_DUMP_GPRS(dump);
        DebugPrintf(g_OpOef2TextureLoadErrMsg);
        op_dump_words_32(&g_OpOef2TexClutOvlSet, g_OpTexcuevDumpLabel);
        op_dump_words_256(g_OpOef2TexClutOvlSet.masks, g_OpTexcuevDumpLabel10);
        op_dump_words_64(g_OpOef2TexClutOvlSet.kinds, g_OpTexcuevDumpLabel110);
        op_dump_words_256(g_OpOef2TexClutOvlSet.resources, g_OpTexcuevDumpLabel150);
        op_dump_words_128(dump, g_OpAllRegDumpLabel);
        func_002EA328(1); /* does not return */
    }

    width = tex->width;
    height = tex->height;
    tbp = tex->header.halfwords[0] & GS_BLOCK_MASK;
    bufferWidth = tex->bufferWidth << 4;
    x = tex->x << 4;
    y = tex->y << 4;
    if (width * height <= IMAGE_MAX_TEXELS) {
        sceGsSetDefLoadImage(request, tbp, bufferWidth / 64, tex->format, x, y, width, height);
        FlushCache(0);
        sceGsSyncPath(0, 0);
        sceGsExecLoadImage(request, DISC_PTR(u8, tex->data));
    } else {
        /* in strips, as in op_gs_loadImage */
        u8 *src;
        u16 base;
        u16 rowWidth;
        int i;
        int nextLine;
        int lines;

        base = tbp;
        src = DISC_PTR(u8, tex->data);
        rowWidth = width;

        for (i = 0; i < height; i = nextLine) {
            nextLine = i + STRIP_LINES;
            lines = height - i;
            if (height >= nextLine) {
                lines = STRIP_LINES;
            }
            sceGsSetDefLoadImage(request, base, bufferWidth / 64, tex->format, x, 0, width, lines);
            FlushCache(0);
            sceGsSyncPath(0, 0);
            sceGsExecLoadImage(request, src);
            src += rowWidth * STRIP_LINES;
            sceGsSyncPath(0, 0);
            base += rowWidth;
        }
    }
    if (flushTextures != 0) {
        sceGsSyncPath(0, 0);
        op_texflush();
    }
}

extern char g_OpOef2ClutLoadErrMsg[];

/* Uploads the palettes of an entry; without data a fatal error. */
void op_oef2_clut_load(Oef2Clut *clut, int flushTextures)
{
    if (clut->data == 0) {
        DebugPrintf(g_OpOef2ClutLoadErrMsg);
        func_002EA328(1);
    }
    op_clut_dma_upload(DISC_PTR(u8, clut->data), clut->paletteCount, clut->address, flushTextures);
}

/* Moves a texture to another block of GS memory; returns the old one. */
int op_oef2_tex_pos_replace(Oef2Texture *tex, int base)
{
    u32 word = tex->header.word;
    int previous = tex->header.halfwords[0] & GS_BLOCK_MASK;

    tex->relocated = 1;
    tex->header.word = (word & ~GS_BLOCK_MASK) | (base & GS_BLOCK_MASK);
    return previous;
}

/* The same, but bits 2 to 7 of the old address are added: its place within 256 blocks (8 pages), in steps of 4 blocks. Returns
 * the new address. */
u16 op_oef2_tex_pos_set(Oef2Texture *tex, int base)
{
    int newBase = (base & GS_BLOCK_MASK) + (tex->header.halfwords[0] & 0xFC);

    tex->relocated = 1;
    tex->header.word = (tex->header.word & ~GS_BLOCK_MASK) | newBase;
    return newBase;
}

/* The two functions for palettes. This one returns the old address. */
u16 op_oef2_clut_change(Oef2Clut *clut, s32 address)
{
    u16 previous = clut->address;
    clut->address = address & GS_BLOCK_MASK;
    clut->relocated = 1;
    return previous;
}

/* Adds the place of the palette within 64 blocks (2 pages), in steps of 4 blocks, and returns the new address. */
u16 op_oef2_clut_change_monster(Oef2Clut *clut, s32 address)
{
    u16 newAddress = (address & GS_BLOCK_MASK) + (clut->address & 0x3C);

    clut->address = newAddress;
    clut->relocated = 1;
    return newAddress;
}

/* Texel (u, v) of the texture as the texture coordinates (s, t, 1, 0). TW and TH in tex0 are the logarithms of the size. */
u_long128 op_tex0_texel_to_stq(u64 tex0, int u, int v);

extern u32 g_OpTexSizeTable[];

/* value / size without the whole part, cut to 1/4096. The EE divides 32-bit values: value has 16 bits. */
static inline float opTexelRatio(int value, s32 size)
{
    s32 rest = (s32)((u32)value << 16) % (s32)((u32)size << 16);

    return (float)((rest >> 4) / size) / 4096.0f;
}

u_long128 op_tex0_texel_to_stq(u64 tex0, int u, int v)
{
    float st[4];
    u_long128 packed;

    st[0] = opTexelRatio(u, (s32)g_OpTexSizeTable[tex0 >> 26 & 0xF]);
    st[1] = opTexelRatio(v, (s32)g_OpTexSizeTable[tex0 >> 30 & 0xF]);
    st[2] = 1.0f;
    st[3] = 0.0f;
    __builtin_memcpy(&packed, st, sizeof(packed));
    return packed;
}

/* Draws a texture into another frame buffer, then restores the frame settings of g_GsEnvInitPacket. */
typedef struct OpTexDrawPacket {
    OpChain10 dma;
    GifTagWords gif;
    GsAdPacket frame;
    GsAdPacket scissor;
    GsAdPacket test;
    GsAdPacket tex1;
    GsAdPacket clamp;
    GsAlphaBytes alpha;
    GsAdPacket tex0;
    u_long128 st0;
    u_long128 rgba;
    struct { s32 x, y; u64 z; } xyz0;
    u_long128 st1;
    struct { s32 x, y; u64 z; } xyz1;
    GifTagWords restoreGif;
    u_long128 restore[4];
} OpTexDrawPacket;

/* base is the destination in GS blocks, (texelX, texelY) the first texel, test the value of TEST, prio the place in the ordering table.
 * color is the factor for the texels, blend and fix the two bytes of ALPHA. bw and bh are in units of 16 pixels. Returns the end of the
 * packet. */
u8 *op_tex_draw_to_frame_packet(u8 *pkt, Oef2Texture *tex, int base, int test, int prio, int texelX, int texelY, int color,
                                u8 blend, u8 fix)
{
    OpTexDrawPacket *packet = (OpTexDrawPacket *)pkt;
    GsEnvPacket *env = &g_GsEnvInitPacket;
    u32 bw = tex->bufferWidth;

    u32 bh = tex->bufferHeight;
    int width = bw << 4;
    int height = bh << 4;
    int x = env->xyoffset.words[0];
    int y = env->xyoffset.words[1];
    u_long128 stq;

    test = (u16)test;
    stq = op_tex0_texel_to_stq(tex->header.tex0, texelX, texelY);

    /* the target becomes the frame buffer */
    packet->gif.tag = SCE_GIF_SET_TAG(1, 0, 1, OP_SPRITE_PRIM, 0, 12);
    packet->gif.registers = (OP_SPRITE_REGS << 28) | 0xEEEEEEE; /* seven A+D, then the sprite */
    packet->frame.data = SCE_GS_SET_FRAME(base / GS_BLOCKS_PER_PAGE, width / 64, SCE_GS_PSMCT32, 0);
    packet->frame.reg = GS_REG_FRAME_1;
    packet->scissor.data = SCE_GS_SET_SCISSOR(0, width - 1, 0, height - 1);
    packet->scissor.reg = GS_REG_SCISSOR_1;
    packet->test.data = test;
    packet->test.reg = GS_REG_TEST_1;
    packet->tex1.data = SCE_GS_SET_TEX1(1, 0, 0, 0, 0, 0, 0); /* no filter */
    packet->tex1.reg = GS_REG_TEX1_1;
    packet->clamp.data = SCE_GS_SET_CLAMP(0, 0, 0, 0, 0, 0); /* repeat */
    packet->clamp.reg = GS_REG_CLAMP_1;
    packet->alpha.blend = blend;
    packet->alpha.fix = fix;
    packet->alpha.reg = GS_REG_ALPHA_1;

    /* the sprite: TEX0 is the seventh register, then two corners */
    packet->st0 = stq;
    {

        u64 tex0Value = *(u64 *)tex;

        packet->tex0.reg = GS_REG_TEX0_1;
        packet->tex0.data = tex0Value;
    }
    {

        int rgba = color;

        MMI_EXPAND_U8X4_SQ(packet, offsetof(OpTexDrawPacket, rgba), rgba);
    }
    packet->xyz0.x = x;
    packet->xyz0.y = y;
    packet->xyz0.z = 0xFFFFFFFE;
    OP_STORE_ST_PLUS_ONE((u8 *)packet, stq);
    packet->xyz1.x = x + (bw << 8);
    packet->xyz1.y = y + (bh << 8);
    packet->xyz1.z = 0xFFFFFFFE;

    packet->restoreGif.tag = SCE_GIF_SET_TAG(1, 1, 0, 0, 0, 4);
    packet->restoreGif.registers = GIF_REGS_AD(4);
    packet->restore[0] = gsEnvQuad(&env->frame);
    packet->restore[1] = gsEnvQuad(&env->scissor);
    packet->restore[2] = gsEnvQuad(&env->test);
    packet->restore[3] = gsEnvQuad(&env->tex1);
    op_packet_add_wot(&packet->dma, sizeof(*packet) / sizeof(Qword), prio, 0);
    return (u8 *)(packet + 1);
}

/* An image tag has the number of its quadwords in the lowest bits. */
#define GIF_NLOOP_MASK 0x7FFF

/* One image upload: the transfer registers inline, the pixels by reference. */
typedef struct OpTim2Upload {
    /* 0x00 */ DmaTag count;
    /* 0x10 */ GsLoadImage image;
    /* 0x70 */ DmaTag reference;
} OpTim2Upload;

/* Puts the upload of a TIM2 picture and its palette into the ordering table. tbp, cbp: the blocks they go to, 0 for those in the file.
 * Returns the end of the packet. */
void *op_tim2_upload_packet(u8 *pkt, int prio, OpTim2 *tim2, s16 tbp, s16 cbp)
{
    Tim2Pic *pic = &tim2->pic;
    OpTim2Upload *upload = (OpTim2Upload *)pkt;
    u8 *data;
    u8 *clut;
    int x;
    int y;
    int bufferWidth;
    u16 width;
    u16 height;

    if (tbp == 0) {
        tbp = pic->gsTex0.parts.low & GS_BLOCK_MASK;
    }
    if (cbp == 0) {
        cbp = (pic->gsTex0.parts.high >> GS_TEX0_CBP_SHIFT) & GS_BLOCK_MASK;
    }
    data = tim2->data;
    clut = data + pic->imageSize;
    if (pic->clutSize != 0) {
        u32 tag;

        sceGsSetDefLoadImage(&upload->image, cbp, 1, SCE_GS_PSMCT32, 0, 0, 16, 16);
        tag = (*(u32 *)&upload->image.giftag2 & GIF_NLOOP_MASK) | DMA_TAG_REF(0);
        MMI_SQ_ZERO(0x70, upload); /* reference */
        upload->reference.tag = tag;
        upload->reference.address = DISC_ADDR(clut);
        upload++;
    }
    if (TIM2_HAS_PLACE(tim2) != 0) {
        x = pic->gsRegs.place.x << 4;
        y = pic->gsRegs.place.y << 4;
        bufferWidth = pic->gsRegs.place.bufferWidth << 4;
        width = pic->width;
        height = pic->height;
    } else {
        x = 0;
        y = 0;
        width = pic->width;
        height = pic->height;
        bufferWidth = width;
    }
    upload->count.tag = DMA_TAG_CNT(6);
    sceGsSetDefLoadImage(&upload->image, tbp, bufferWidth / 64, g_OpTim2PsmTable[pic->imageType], x, y, width, height);
    {
        u32 tag = (*(u32 *)&upload->image.giftag2 & GIF_NLOOP_MASK) | DMA_TAG_REF(0);
        MMI_SQ_ZERO(0x70, upload); /* reference */
        upload->reference.address = DISC_ADDR(data);
        upload->reference.tag = tag;
    }
    op_packet_add_ot_main(pkt, 1, prio, 0);
    upload++;
    MMI_SQ_ZERO(0, pkt);
    ((OpTim2Upload *)pkt)->count.tag = DMA_TAG_CNT(6);
    op_packet_add_ot_main(upload, 1, prio, 0);
    return &upload->image;
}

extern u8 g_OpPsmBlockSizeTable[]; /* texel size for each GS pixel format: width * height * size / 4096 is in blocks */

/* Adds a texture or palette to the resident set and removes the entries of the users in mask that share GS memory with it.
 * Two rectangles in a buffer with the same base and width may lie side by side. Returns the index, or -1 if other users have
 * the entry already or the set is full. */
int op_oef2_tex_clut_ovl_add(void *resource, int mask, int kind)
{
    Oef2ResidentSet *slots = &g_OpOef2TexClutOvlSet;
    int base, left, top, stride, lastX, lastY, format;
    int right, bottom, baseEnd;
    int i;
    int kept;
    int present;

    if (kind == OEF2_TEXTURE) {
        Oef2Texture *added = resource;
        left = added->x << 4;
        top = added->y << 4;
        stride = added->bufferWidth << 4;
        lastX = added->width - 1;
        lastY = added->height - 1;
        format = added->format;
        base = added->header.word & GS_BLOCK_MASK;
    } else {
        Oef2Clut *added = resource;
        format = added->format;
        left = 0;
        top = 0;
        base = added->address;
        stride = 16;
        lastX = 15;
        lastY = 15;
    }

    /* the new entry as a rectangle and as a range of blocks */
    right = left + lastX;
    bottom = top + lastY;
    baseEnd = base + ((stride * lastY * g_OpPsmBlockSizeTable[format]) / 4096) - 1;

    /* mask 0 for each old entry of these users that overlaps it */
    for (i = 0; i < OEF2_QUEUE_CAPACITY; i++) {
        if (slots->masks[i] & mask) {
            int oldBase, oldLeft, oldTop, oldStride, oldLastX, oldLastY, oldFormat;
            int oldBaseEnd;

            if (slots->kinds[i] == OEF2_TEXTURE) {
                Oef2Texture *old = slots->resources[i];
                oldBase = old->header.word & GS_BLOCK_MASK;
                oldLeft = old->x << 4;
                oldTop = old->y << 4;
                oldStride = old->bufferWidth << 4;
                oldLastX = old->width - 1;
                oldLastY = old->height - 1;
                oldFormat = old->format;
            } else {
                Oef2Clut *old = slots->resources[i];
                oldLeft = 0;
                oldTop = 0;
                oldStride = 16;
                oldLastX = 15;
                oldFormat = old->format;
                oldLastY = 15;
                oldBase = old->address;
            }

            oldBaseEnd = oldBase + ((oldStride * oldLastY * g_OpPsmBlockSizeTable[oldFormat]) / 4096) - 1;
            if ((oldBase >= base && baseEnd >= oldBase) || (oldBase < base && oldBaseEnd >= base)) {
                if (base == oldBase && stride == oldStride) {
                    if (oldLeft >= left ? (right < oldLeft) : (oldLeft + oldLastX < left)) {
                        continue;
                    }
                    if (oldTop >= top ? (bottom < oldTop) : (oldTop + oldLastY < top)) {
                        continue;
                    }
                }
                slots->masks[i] = 0;
            }
        }
    }

    /* the others move to the front, the rest is emptied */
    present = 0;
    kept = 0;
    for (i = 0; i < OEF2_QUEUE_CAPACITY; i++) {
        if (slots->masks[i] != 0) {
            slots->masks[kept] = slots->masks[i];
            slots->kinds[kept] = slots->kinds[i];
            slots->resources[kept] = slots->resources[i];
            kept++;
            if (slots->resources[i] == resource) {
                present++;
            }
        }
    }

    for (i = kept; i < OEF2_QUEUE_CAPACITY; i++) {
        slots->masks[i] = 0;
        slots->kinds[i] = 0;
        slots->resources[i] = 0;
    }

    if (present != 0) {
        return -1;
    }
    if (kept >= OEF2_QUEUE_CAPACITY) {
        return -1;
    }

    slots->masks[kept] = mask;
    slots->kinds[kept] = kind;
    slots->resources[kept] = resource;
    slots->limit = kept + 1;
    return kept;
}

/* While the resident set is in use, only textures and palettes in these blocks go through the queue. */
#define QUEUE_ONLY_BASE 0x3800
#define QUEUE_ONLY_BLOCKS 0x400

/* Writes a request behind the last one; one of tex and clut is 0. */
static inline void opQueueAdd(Oef2UploadQueue *queue, u16 count, Oef2Texture *tex, Oef2Clut *clut, int mask)
{
    int slot;

    queue->count = count + 1;
    slot = (queue->head + count) & (OEF2_QUEUE_CAPACITY - 1);
    queue->textures[slot] = tex;
    queue->palettes[slot] = clut;
    queue->masks[slot] = mask;
}

/* Requests the upload of a texture for the users in mask. Returns 0, or -1 without data or without a free place. */
int op_oef2_tex_cue(Oef2Texture *tex, int mask)
{
    Oef2UploadQueue *queue;
    u16 count;
    u32 tbp;

    if (tex == 0) {
        return -1;
    }
    if (tex->data == 0) {
        return -1;
    }
    tbp = tex->header.word & GS_BLOCK_MASK;
    if ((tbp < QUEUE_ONLY_BASE || tbp >= QUEUE_ONLY_BASE + QUEUE_ONLY_BLOCKS) && g_OpTexVdispLoadTrigger != 0) {
        if (op_oef2_tex_clut_ovl_add(tex, mask, OEF2_TEXTURE) < 0) {
            return -1;
        }
    } else {
        queue = &g_OpOef2CueRing;
        count = queue->count;
        if (count >= OEF2_QUEUE_CAPACITY) {
            return -1;
        }
        opQueueAdd(queue, count, tex, 0, mask);
    }
    return 0;
}

/* The same for palettes. */
int op_oef2_clut_cue(Oef2Clut *clut, int mask)
{
    Oef2UploadQueue *queue;
    u16 count;

    if (clut == 0) {
        return -1;
    }
    if (clut->data == 0) {
        return -1;
    }
    if ((u16)(clut->address - QUEUE_ONLY_BASE) >= QUEUE_ONLY_BLOCKS && g_OpTexVdispLoadTrigger != 0) {
        if (op_oef2_tex_clut_ovl_add(clut, mask, OEF2_CLUT) < 0) {
            return -1;
        }
    } else {
        queue = &g_OpOef2CueRing;
        count = queue->count;
        if (count >= OEF2_QUEUE_CAPACITY) {
            return -1;
        }
        opQueueAdd(queue, count, 0, clut, mask);
    }
    return 0;
}

/* Requests the textures and the palettes start to end of a file. */
int op_oef2_tex_clut_cue_multi(Oef2Hdr *resource, u16 start, u16 end, int mask)
{
    u16 textureEnd;
    u16 clutEnd;
    int i;

    if (resource->cnt[OEF2_TABLE_TEXTURES] == 0 && resource->cnt[OEF2_TABLE_CLUTS] == 0) {
        return 0;
    }
    textureEnd = end + 1;
    clutEnd = end + 1;
    if (textureEnd >= resource->cnt[OEF2_TABLE_TEXTURES]) {
        textureEnd = resource->cnt[OEF2_TABLE_TEXTURES];
    }
    if (clutEnd >= resource->cnt[OEF2_TABLE_CLUTS]) {
        clutEnd = resource->cnt[OEF2_TABLE_CLUTS];
    }
    for (i = start; i < textureEnd; i++) {
        op_oef2_tex_cue(op_oef2_a_get(resource, OEF2_TABLE_TEXTURES, i), mask);
    }
    for (i = start; i < clutEnd; i++) {
        op_oef2_clut_cue(op_oef2_a_get(resource, OEF2_TABLE_CLUTS, i), mask);
    }
    NO_RESULT;
}

enum { QUEUE_BYTES_PER_CALL = 0x100000 };

/* Works off the queue until QUEUE_BYTES_PER_CALL are sent; the rest waits for the next call. */
void op_oef2_tex_clut_cue_loop(void)
{
    Oef2UploadQueue *queue = &g_OpOef2CueRing;
    u16 head;
    u16 i;
    int total;

    if (queue->count != 0) {
        total = 0;
        head = queue->head;
        for (i = 0; i < queue->count;) {
            u16 slot = (head + i) % OEF2_QUEUE_CAPACITY;
            Oef2Texture *tex = queue->textures[slot];
            Oef2Clut *clut;

            if (tex != 0) {
                op_oef2_texture_load(tex, 1);
                queue->textures[slot] = 0;
                queue->masks[slot] = 0;
                total += tex->size;
            }
            clut = queue->palettes[slot];
            if (clut != 0) {
                op_oef2_clut_load(clut, 1);
                queue->palettes[slot] = 0;
                queue->masks[slot] = 0;
                /* Bug of the original: size16 is in bytes already, so a palette counts 16 times. The limit can come too early;
                 * the rest then waits for the next call. */
                total += clut->size16 * 16;
            }
            i++;
            if (total >= QUEUE_BYTES_PER_CALL) {
                break;
            }
        }
        queue->count -= i;
        queue->head = (head + i) % OEF2_QUEUE_CAPACITY;
    }
}

/* Is a request of the users in mask still waiting? -1 yes, 0 no. */
int op_oef2_tex_clut_cue_check(int mask)
{
    Oef2UploadQueue *queue = &g_OpOef2CueRing;
    u16 count = queue->count;
    u16 head = queue->head;
    u16 i;

    for (i = 0; i < count; i++) {
        if (queue->masks[(u16)((head + i) % OEF2_QUEUE_CAPACITY)] & mask) {
            return -1;
        }
    }
    return 0;
}

/* Sends the whole queue at once and empties it. */
void op_oef2_tex_clut_cue_trans(int unusedMask)
{
    Oef2UploadQueue *queue = &g_OpOef2CueRing;
    int i;

    for (i = 0; i < OEF2_QUEUE_CAPACITY; i++) {
        Oef2Texture *tex = queue->textures[i];
        Oef2Clut *clut = queue->palettes[i];

        if (tex != 0) {
            op_oef2_texture_load(tex, 1);
        }
        if (clut != 0) {
            op_oef2_clut_load(clut, 1);
        }
        queue->textures[i] = 0;
        queue->palettes[i] = 0;
        queue->masks[i] = 0;
    }
    queue->head = 0;
    queue->count = 0;
}

/* Sends the entries of the resident set that belong to the users in mask; they stay. */
void op_oef2_tex_clut_ovl_trans(u32 mask)
{
    if (g_OpTexVdispLoadTrigger != 0) {
        Oef2ResidentSet *slots = &g_OpOef2TexClutOvlSet;
        int i;

        if (slots->limit != 0) {
            for (i = 0; i < slots->limit; i++) {
                if (slots->masks[i] & mask) {
                    if (slots->kinds[i] == OEF2_TEXTURE) {
                        op_oef2_texture_load(slots->resources[i], 1);
                    } else {
                        op_oef2_clut_load(slots->resources[i], 1);
                    }
                }
            }
        }
    }
}

/* Takes the entries of the users in mask out of the resident set. */
void op_oef2_tex_clut_ovl_clear(u32 mask)
{
    Oef2ResidentSet *slots = &g_OpOef2TexClutOvlSet;
    int last = -1;
    int i;

    for (i = 0; i < OEF2_QUEUE_CAPACITY; i++) {
        if (slots->masks[i] != 0) {
            if (slots->masks[i] & mask) {
                slots->masks[i] = 0;
            } else {
                last = i;
            }
        }
    }
    slots->limit = last + 1;
}

extern u8 g_OpFrameTexFullSize;

enum { TEXTURE_ID_FRAME_COPY = -0x8000 };

/* The descriptor of texture id of a file. A negative id stands for the picture on the screen: TEXTURE_ID_FRAME_COPY the copy behind the
 * frame buffers, else the frame buffer in use (even) or the other one (odd), as a texture of 512 x 512 or 512 x 128 texels. */
void op_oef2_tex0_get(Oef2Hdr *resource, s16 id, Oef2TextureCopy *out)
{
    int base;

    if (id >= 0) {
        u_long128 *texture = op_oef2_a_get(resource, OEF2_TABLE_TEXTURES, id);
        out->quadwords[0] = texture[0];
        out->quadwords[1] = texture[1];
        return;
    }
    if (g_OpFrameTexFullSize != 0) {
        if (id == TEXTURE_ID_FRAME_COPY) {
            out->packed.tex0 = SCE_GS_SET_TEX0(OP_FRAME_COPY_BASE, 8, SCE_GS_PSMCT16S, 9, 9, 0, 0, 0, 0, 0, 0, 0);
            out->texture.format = SCE_GS_PSMCT16S;
        } else {
            base = g_GsEnvFrameEntry & GS_FRAME_FBP_MASK;
            if (!(id & 1)) {
                base *= GS_BLOCKS_PER_PAGE;
            } else if (base != 0) {
                base = 0;
            } else {
                base = OP_FRAME_BLOCKS;
            }
            out->packed.tex0 = SCE_GS_SET_TEX0(base, 8, SCE_GS_PSMCT24, 9, 9, 0, 0, 0, 0, 0, 0, 0);
            out->texture.format = SCE_GS_PSMCT24;
        }
        out->packed.origin = 0x20200000; /* at 0, 0; 32 x 32 units of 16 pixels */
        out->packed.dimensions = 0x2000200; /* 512 x 512 */
        out->texture.size = 0;
        out->texture.data = 0;
        out->texture.pad19[0] = 0;
    } else {
        if (id == TEXTURE_ID_FRAME_COPY) {
            base = OP_FRAME_COPY_BASE;
        } else {
            base = g_GsEnvFrameEntry & GS_FRAME_FBP_MASK;
            if (!(id & 1)) {
                base *= GS_BLOCKS_PER_PAGE;
            } else if (base != 0) {
                base = 0;
            } else {
                base = OP_FRAME_BLOCKS;
            }
        }
        out->packed.tex0 = SCE_GS_SET_TEX0(base, 8, SCE_GS_PSMCT32, 9, 7, 0, 0, 0, 0, 0, 0, 0);
        out->packed.origin = 0x8200000; /* at 0, 0; 32 x 8 units of 16 pixels */
        out->packed.dimensions = 0x800200; /* 512 x 128 */
        out->texture.size = 0;
        out->texture.data = 0;
        out->texture.format = SCE_GS_PSMCT32;
        out->texture.pad19[0] = 0;
    }
}

/* Copies an Oef2Texture. */
void op_texinfo_copy(u_long128 *dst, u_long128 *src)
{
    dst[0] = src[0];
    dst[1] = src[1];
}

/* Copies an Oef2Clut. */
void op_clutinfo_copy(u_long128 *dst, u_long128 *src)
{
    dst[0] = src[0];
}

/* Empty; MsEtEffectReadTex hands it the file that it has read. */
void op_et_battle_tex_load(void *buf)
{
}

extern u8 g_OpEtTexOef2[];

enum { SHARED_TEXTURES = 6 };

/* Uploads the textures and palettes that all effects share. */
void op_et_tex_load(void)
{
    Oef2Hdr *file;
    int i;

    if (g_OpSysFlags.etTexLoadTrigger != 0) {
        file = (Oef2Hdr *)g_OpEtTexOef2;
        op_oef2_set2(file);
        for (i = 0; i < SHARED_TEXTURES; i++) {
            op_oef2_texture_load(op_oef2_a_get(file, OEF2_TABLE_TEXTURES, i), 1);
            op_oef2_clut_load(op_oef2_a_get(file, OEF2_TABLE_CLUTS, i), 1);
        }
    }
}

/* Switches between the resident set (1) and the queue (0) for new requests. */
void op_tex_vdisp_load_triger(u8 on)
{
    g_OpTexVdispLoadTrigger = on;
}

extern u8 g_OpEtTexLoadTrigger;

/* Uploads the textures and palettes that the used slots of the handle pool hold. */
void op_tex_pool_load(void)
{
    int i;
    int j;

    if (g_OpEtTexLoadTrigger != 0) {
        HandlePool *pool = &g_OpusHandlePool;

        for (i = 0; i < OP_MONSTER_FILES; i++) {
            if (pool->textureMask.used[i] != 0) {
                for (j = 0; j < 2; j++) {
                    if (pool->tex[i][j] != 0) {
                        op_oef2_texture_load(EE_GET(struct Oef2Texture *, pool->tex[i][j]), 1);
                    }
                    if (pool->clut[i][j] != 0) {
                        op_oef2_clut_load(EE_GET(struct Oef2Clut *, pool->clut[i][j]), 1);
                    }
                }
            }
        }
    }
}

/* Sets the GS registers of the frame, then sends all waiting uploads. */
void op_gs1_transfer_flush(void)
{
    op_gs1_transfer();
    op_oef2_tex_clut_cue_trans(0xFFFF);
}
