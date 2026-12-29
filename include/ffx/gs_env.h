#ifndef FFX_GS_ENV_H
#define FFX_GS_ENV_H

/* Packets that set the GS up for drawing, and the frame buffer and texture addresses of the effects. */

#include "ffx/types.h"

/* Model packets set the count and address in a single doubleword store. */
typedef struct {
    u64 tag, upper;
} DmaTagPair;

/* GIFtag written as two doublewords. The low nibble of registers is REGS0. */
typedef struct GifPacketTag {
    u64 tag, registers;
} GifPacketTag;

/* YI issues four individual word stores for both the GIFtag and A+D
 * writes. The doubleword forms change the stores and constant loads. */
typedef struct {
    u32 tagLo, tagHi;
    u32 regsLo, regsHi;
} GifTagWords;

typedef struct {
    u32 dataLo, dataHi;
    u32 regLo, regHi;
} GsAdWords;

typedef union {
    GsAdPacket ad;
    u_long128 quad;
    s32 words[4];
} GsEnvEntry;

/* A DMA tag as the controller reads it, so the address is a 32-bit word on every host. The upper half can hold two VIF codes. */
typedef struct DmaTag {
    u32 tag;
    u32 address;
    u64 vif;
} DmaTag;

/* A+D pair for ALPHA, written by bytes: the four selectors of the blend formula, and the factor FIX. */
typedef struct GsAlphaBytes {
    u8 blend;
    u8 pad1[3];
    u8 fix;
    u8 pad5[3];
    u64 reg;
} GsAlphaBytes;

/* The two packets use the same GS context with different Z write masks. */
typedef struct {
    OpChain10 dma;
    union {
        GifPacketTag fields;
        u_long128 quad;
    } gif;
    GsEnvEntry frame;
    GsEnvEntry zbuf;
    GsEnvEntry xyoffset;
    GsEnvEntry scissor;
    GsEnvEntry test;
    GsEnvEntry tex1;
    GsEnvEntry texa;
    GsEnvEntry clamp;
    GsEnvEntry fogcol;
} GsEnvPacket;

/* Reads of an A+D pair through a pointer of the type that is read: the whole pair, the register value, the register address, the low
 * word of the value. As a member of the union the same read would be ordered behind every store before it. */
static inline u_long128 gsEnvQuad(const GsEnvEntry *entry)
{
    const u_long128 *quad = &entry->quad;
    return *quad;
}

static inline u64 gsEnvData(const GsEnvEntry *entry)
{
    const u64 *data = &entry->ad.data;
    return *data;
}

static inline u64 gsEnvRegister(const GsEnvEntry *entry)
{
    const u64 *reg = &entry->ad.reg;
    return *reg;
}

static inline u32 gsEnvLowWord(const GsEnvEntry *entry)
{
    const u32 *word = (const u32 *)entry->words;
    return *word;
}

/* GS memory in blocks of 256 bytes, the unit of TBP: each of the two frame buffers (512 x 416, 32 bits) takes OP_FRAME_BLOCKS. The
 * effects keep a copy of a frame behind them. FBP of the register FRAME counts pages of 32 blocks. */
#define OP_FRAME_WIDTH 512
#define OP_FRAME_HEIGHT 416
#define OP_FRAME_BLOCKS 0xD00
#define OP_FRAME_COPY_BASE (2 * OP_FRAME_BLOCKS)
#define GS_BLOCKS_PER_PAGE 32
#define GS_BLOCK_COUNT 0x4000
#define GS_BLOCK_MASK (GS_BLOCK_COUNT - 1) /* TBP and CBP have 14 bits */
#define GS_TEX0_CBP_SHIFT 5                /* place of CBP in the upper word of TEX0 */
#define GS_FRAME_FBP_MASK 0x1FF

/* The effect code clears GS memory from here to the end when it starts (op_init_ffx). */
#define OP_TEXTURE_BASE 0x3400

/* GIF tag of a textured, blended sprite with ST coordinates. The user brings ffx/gs_prim.h and ffx/gs_values.h. */
#define OP_SPRITE_PRIM (GS_PRIM_SPRITE | GS_PRIM_TEXTURED | GS_PRIM_BLEND)
#define OP_SPRITE_REGS (GIF_REGS4(GIF_REG_ST, GIF_REG_RGBAQ, GIF_REG_XYZF2, GIF_REG_ST) | (GIF_REG_XYZF2 << 16))
#define GIF_REGS_AD(n) (0xEEEEEEEEEEEEEEEEULL >> (64 - 4 * (n)))

extern GsEnvPacket g_AbmapGsEnvPacket; /* Sphere Grid copy */
extern GsEnvPacket g_GsEnvInitPacket;
extern GsEnvPacket g_OpMdGsEnvPacket;

#endif
