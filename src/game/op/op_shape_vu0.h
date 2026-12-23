#ifndef FFX_OP_SHAPE_VU0_H
#define FFX_OP_SHAPE_VU0_H

/*
 * Reconstructed VU0/MMI shape-drawing and OT-linking macros for op_shape_draw.
 * The original function in op_2B6B50.c was written in C (ee-gcc 2.95) with
 * inline-asm macros for the six VU0 transform loops and the OT packet linker.
 * Raw .word encodings are VU0 instructions ee-as 2.9 cannot encode (vclipw with a partial dest field, vsqrt Q);
 * each carries its mnemonic in a comment.
 */

#include "vu0.h"
#include "ffx/model_draw.h"


#include "op_md_c.h"

#define OP_VU0_LOAD_CLIP_BOUNDS(clip) \
    (vu0_regs.vf[12] = vu0m_load(&(clip)->bounds[0]), vu0_regs.vf[13] = vu0m_load(&(clip)->bounds[1]), \
     vu0_regs.vf[14] = vu0m_load(&(clip)->bounds[2]))

static inline void OP_OT_LINK_PACKET(void *table, void *packet, s32 index, s32 qwc)
{
    u32 tag[4] = { 0, 0, 0, 0 };

    tag[0] = 0x20000000 | (qwc - 1);
    __builtin_memcpy(packet, tag, sizeof(tag));
    opMdLinkPacket((OpChain10 *)table + index, packet, packet);
}

/* p = the 28.4 point (x, y, 0, 1) times matrix, over w. Returns w. */
static inline float opShapeProject(Vu0Vec *p, const Vu0Vec *matrix, const s16 *xy)
{
    float w;

    *p = vu0m_xform(matrix, xy[0] * (1.0f / 16.0f), xy[1] * (1.0f / 16.0f), 0.0f, 1.0f);
    w = p->f[3];
    *p = vu0m_scalev(*p, vu0m_div(1.0f, w), 3);
    return w;
}

/* One packet of 7 (sprite) or 14 (quad) quadwords for each visible shape: TEX0, ALPHA, then texture coordinates, colour
 * and position per corner. Returns the end of the packets; *drawn = their number.
 * A record of verts is the corners (28.4) and the texture rectangle (u, v, width, height, 4.12), one of attrs is a colour,
 * two ALPHA bytes and the palette offset.
 * fog: the rows of g_OpFogParam; bit 0x400 and 0x800 of the flags select one of two curves for the colour and for the fog
 * value, which come from the depth of the first corner. */
static inline u8 *opShapeTransform(const OpShapePacket *shape, const ShapeDrawParams *draw, const s16 *verts, const u8 *attrs,
                                   u8 *out, u32 *drawn, int corners, const Vu0Vec *fog)
{
    const Vu0Vec *bounds = &vu0_regs.vf[12];
    const void *depthMatrix = draw->secondMatrix != 0 || fog == 0 ? EE_GET(void *, draw->secondMatrix) : EE_GET(void *, draw->matrix);
    Vu0Vec matrix[4], second[4], scale = vu0m_scalev(opMdBytes(draw->color.word), 1.0f / 128.0f, 4);
    u64 tex0 = (u64)shape->tex0.value + (((u64)(u16)draw->params.p1 << 37) | (u16)draw->params.p0);
    int i, k;

    vu0m_load4(matrix, EE_GET(void *, draw->matrix));
    if (depthMatrix != 0) {
        vu0m_load4(second, depthMatrix);
    }
    *drawn = 0;
    for (i = shape->count; i > 0; i--, verts += corners * 2 + 4, attrs += 8) {
        const s16 *rect = verts + corners * 2;
        Vu0Vec p[4], color, uv;
        s32 word[4] = { 0, 0, 0, 0 };
        u32 tag[4] = { 0, 0, 0, 0 };
        float depth = 0.0f, z = 0.0f;

        for (k = 0; k < corners; k++) {
            float w = opShapeProject(&p[k], matrix, verts + k * 2);

            if (k == 0) {
                depth = w;
            }
            if (!(w > 0.0f) && (k == 0 || corners == 4)) {
                break;
            }
            if (depthMatrix != 0) {
                Vu0Vec d;

                /* The z comes from the second projection. The original uses the one of the first corner for both corners of
                 * a sprite, and the first projection for the last corner of a quad. */
                if (corners == 4 ? k < 3 : k == 0) {
                    opShapeProject(&d, second, verts + k * 2);
                    z = d.f[2];
                }
                if (k < 3) {
                    p[k].f[2] = z;
                }
            }
        }
        if (k < corners || opMdOutside(p, corners, bounds)) {
            continue;
        }

        color = vu0m_mulv(opMdBytes(*(const u32 *)attrs), scale, 4);
        if (fog != 0) {
            const Vu0Vec *fade = &fog[draw->flags & 0x400 ? 2 : 4], *curve = &fog[draw->flags & 0x800 ? 1 : 3];

            color = vu0m_scalev(vu0m_scalev(color, opMdLimit(depth * fade->f[0] + fade->f[2], fade->f[3], 0.0f), 4), 1.0f / 128.0f, 4);
            word[0] = vu0m_ftoi(opMdLimit(depth * curve->f[0] + curve->f[3], curve->f[3], curve->f[1]) * 16.0f);
            word[1] = word[2] = word[3] = word[0];
        }
        if (corners == 4) {
            word[0] |= MD_NO_KICK;
            word[1] |= MD_NO_KICK;
        }
        color = vu0m_ftoiv(color, 0, 4);

        /* TEX0 with the palette offset: the two words are added on their own */
        tag[0] = (u32)tex0;
        tag[1] = (u32)(tex0 >> 32) + ((u32)attrs[7] << 5);
        vu0m_copy(out, tag);
        tag[0] = attrs[4];
        tag[1] = attrs[5];
        tag[2] = 0x42;
        vu0m_copy(out + 0x10, tag);
        out += 0x20;
        for (k = 0; k < corners; k++) {
            int right = corners == 4 ? k & 1 : k, down = corners == 4 ? k >> 1 : k;

            uv = vu0m_vec(rect[0] * (1.0f / 4096.0f), rect[1] * (1.0f / 4096.0f), 1.0f, 0.0f);
            uv.f[0] += right ? rect[2] * (1.0f / 4096.0f) : 0.0f;
            uv.f[1] += down ? rect[3] * (1.0f / 4096.0f) : 0.0f;
            vu0m_store(out, uv);
            /* a sprite has one colour, between the two pairs of coordinates */
            if (corners == 4 || k == 0) {
                vu0m_store(out + 0x10, color);
                out += 0x10;
            }
            p[k] = vu0m_ftoiv(p[k], 4, 3);
            p[k].i[3] = word[k];
            vu0m_store(out + 0x10, p[k]);
            out += 0x20;
        }
        ++*drawn;
    }
    return out;
}
/* The asm also advances verts and attrs, which the caller does not use again */
#define OP_SHAPE_TRANSFORM(shape, draw, verts, attrs, pkt, drawn, corners, fog) \
    ((pkt) = opShapeTransform(shape, draw, verts, attrs, pkt, &(drawn), corners, (const Vu0Vec *)(fog)))
#define OP_SHAPE_TRANSFORM_SPRITE(shape, draw, verts, attrs, pkt, drawn) \
    OP_SHAPE_TRANSFORM(shape, draw, verts, attrs, pkt, drawn, 2, 0)
#define OP_SHAPE_TRANSFORM_SPRITE_DUAL(shape, draw, verts, attrs, pkt, drawn) \
    OP_SHAPE_TRANSFORM(shape, draw, verts, attrs, pkt, drawn, 2, 0)
#define OP_SHAPE_TRANSFORM_SPRITE_FOG(shape, draw, verts, attrs, pkt, drawn) \
    OP_SHAPE_TRANSFORM(shape, draw, verts, attrs, pkt, drawn, 2, &g_OpFogParam)
#define OP_SHAPE_TRANSFORM_QUAD(shape, draw, verts, attrs, pkt, drawn) \
    OP_SHAPE_TRANSFORM(shape, draw, verts, attrs, pkt, drawn, 4, 0)
#define OP_SHAPE_TRANSFORM_QUAD_DUAL(shape, draw, verts, attrs, pkt, drawn) \
    OP_SHAPE_TRANSFORM(shape, draw, verts, attrs, pkt, drawn, 4, 0)
#define OP_SHAPE_TRANSFORM_QUAD_FOG(shape, draw, verts, attrs, pkt, drawn) \
    OP_SHAPE_TRANSFORM(shape, draw, verts, attrs, pkt, drawn, 4, &g_OpFogParam)


#endif /* FFX_OP_SHAPE_VU0_H */
