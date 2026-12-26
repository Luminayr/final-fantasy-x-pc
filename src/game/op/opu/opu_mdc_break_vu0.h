#ifndef FFX_OPU_MDC_BREAK_VU0_H
#define FFX_OPU_MDC_BREAK_VU0_H

/*
 * Blocks of opus_mdc_break_calc_draw, which draws a model that breaks into its triangles (pieces):
 *   OP_MDC_BREAK_INIT_VU0     once: the clip bounds, the masks for the packets, the counters at 0
 *   OP_MDC_BREAK_DRAW_PIECE   for each piece: project it with ctx->viewPiece, write its packet, send every eight over PATH3
 * Raw .word encodings are VU0 instructions ee-as 2.9 cannot encode (vclipw with a partial dest field, vsqrt Q);
 * each carries its mnemonic in a comment.
 */

/* An address that the draw block loads as a word. Written through this union the two keep their place among the other
 * stores of the setup. */
typedef union {
    void *pointer;
    u32 word;
} MdcBreakAddress;

/* OP_MDC_BREAK_DRAW_PIECE alternates two 0x800-byte DMA buffers. */
typedef struct {
    Vec4 viewLocal[4];
    Vec4 viewPiece[4];
    Vec4 identity[4];
    u8 reservedC0[0x140];
    s32 processed;
    s32 pieces;
    u32 batchPieces;
    u8 reserved20C[0x14];
    u32 packingMasks[2][4];
    MdcBreakAddress base;
    MdcBreakAddress cursor;
    u32 bufferIndex;
} MdcBreakContext;

typedef struct {
    u64 dma[2];
    u64 gif[2];
    struct {
        u32 value;
        u32 high;
        u64 reg;
    } alpha;
    u_long128 test;
    u_long128 zbuf;
    GsAdPacket clamp;
} MdcBreakSetup;

typedef struct {
    Qword buffers[2][128];
    MdcBreakSetup setup;
    u8 reserved1060[0xA0];
    Qword pieceTag;
    u8 reserved1110[0x2F0];
    MdcBreakContext context;
    u8 reserved1650[0x1B0];
} MdcBreakScratch;


/* packet = GIF data of one triangle: TEX0, then colour, texture coordinates and position of three corners (GS packed mode).
 * m projects the piece, bounds are ModelClipData.bounds: the first one is the centre of the visible volume, the three w
 * are its half depth, the half width that must be reached and the one that must not be left. Returns 0 if the piece is transparent, behind the camera or outside the volume. */
static inline int vu0m_mdc_break_piece(void *packet, const MdcBreakPiece *piece, const void *m, const void *bounds)
{
    Vu0Vec *out = packet, rows[4], limit[3], v[3], hi, lo, st;
    const float *uv[3];
    int i, k;

    if (piece->color >> 24 == 0) {
        return 0;
    }
    out[2] = out[5] = out[8] = vu0m_unpack_u8x4(piece->color);
    vu0m_load4(rows, m);
    __builtin_memcpy(limit, bounds, sizeof(limit));
    for (i = 0; i < 3; i++) {
        const float *p = piece->vertices[i];

        v[i] = vu0m_xform(rows, p[0], p[1], p[2], 1.0f);
        if (v[i].f[3] <= 0.0f) {
            return 0;
        }
        v[i].f[3] = vu0m_div(1.0f, v[i].f[3]);
        v[i] = vu0m_scalev(v[i], v[i].f[3], 3);
    }
    hi = lo = vu0m_subv(v[0], limit[0], 3);
    for (i = 1; i < 3; i++) {
        Vu0Vec d = vu0m_subv(v[i], limit[0], 3);

        for (k = 0; k < 3; k++) {
            hi.f[k] = d.f[k] > hi.f[k] ? d.f[k] : hi.f[k];
            lo.f[k] = d.f[k] < lo.f[k] ? d.f[k] : lo.f[k];
        }
    }
    for (k = 0; k < 2; k++) {
        /* wholly outside the first limit, or partly outside the second, which the GS cannot draw */
        if (hi.f[k] < -limit[1].f[3] || lo.f[k] > limit[1].f[3] || hi.f[k] > limit[2].f[3] || lo.f[k] < -limit[2].f[3]) {
            return 0;
        }
    }
    if (hi.f[2] < -limit[0].f[3] || lo.f[2] > limit[0].f[3]) {
        return 0;
    }
    out[0].i[0] = piece->tex0[0];
    out[0].i[1] = piece->tex0[1];
    out[0].i[2] = 6; /* GS register TEX0_1 */
    out[0].i[3] = 0;
    uv[0] = piece->uv0;
    uv[1] = piece->uv1;
    uv[2] = piece->uv2;
    for (i = 0; i < 3; i++, out += 3) {
        st = vu0m_scalev(vu0m_vec(uv[i][0], uv[i][1], 1.0f, 0.0f), v[i].f[3], 3);
        v[i] = vu0m_ftoiv(v[i], 4, 3);
        v[i].i[3] = 0;
        out[1] = st;
        out[3] = v[i];
    }
    return 1;
}

/* Send the filled buffer over the GIF DMA channel and go on with the other one */
static inline void vu0m_mdc_break_send(MdcBreakContext *ctx, MdcBreakScratch *spr)
{
    DmaChannel *gif = DMA_GIF_CHANNEL;
    Qword *buffer = spr->buffers[ctx->bufferIndex];
    u32 count = ctx->batchPieces;
    u32 quads = count * (u32)(spr->pieceTag.ul64[0] >> 60) + 1; /* registers per piece, and the tag */

    ctx->batchPieces = 0;
    while (gif->chcr.word & 0x100) {
    }
    buffer[0].ul64[0] = 0x70000000 | quads; /* DMA tag "end" */
    buffer[0].ul64[1] = 0;
    buffer[1] = spr->pieceTag;
    buffer[1].ul64[0] = (buffer[1].ul64[0] & ~(u64)0xFF) | count;
    gif->tadr = DMA_SCRATCHPAD_ADDR(buffer);
    gif->qwc = 0;
    gif->chcr.word = 0x105;
    ctx->bufferIndex ^= 1;
    ctx->cursor.pointer = &spr->buffers[ctx->bufferIndex][2];
}

static inline void vu0m_mdc_break_draw(const MdcBreakPiece *piece, MdcBreakContext *ctx, MdcBreakScratch *spr)
{
    if (vu0m_mdc_break_piece(ctx->cursor.pointer, piece, ctx->viewPiece, &vu0_regs.vf[27])) {
        ctx->batchPieces++;
        ctx->pieces++;
        ctx->cursor.pointer = (Qword *)ctx->cursor.pointer + 10;
        if (ctx->batchPieces >= 8) {
            vu0m_mdc_break_send(ctx, spr);
        }
    }
    ctx->processed++;
}

#define OP_MDC_BREAK_INIT_VU0(clip, ctx) \
    (__builtin_memcpy(&vu0_regs.vf[27], (clip)->bounds, sizeof((clip)->bounds)), \
     (ctx)->processed = 0, (ctx)->pieces = 0, (ctx)->batchPieces = 0)
#define OP_MDC_BREAK_DRAW_PIECE(piece, ctx, spr) vu0m_mdc_break_draw(piece, ctx, spr)


#endif
