#ifndef FFX_OP_SHAPE_VU0_H
#define FFX_OP_SHAPE_VU0_H

/*
 * Blocks of op_shape_draw (op_2B6B50.c), which draws 2D shapes: OP_VU0_LOAD_CLIP_BOUNDS first, then one of six loops that
 * write all visible sprites or quads into one packet, then OP_OT_LINK_PACKET if it goes into an ordering table.
 * The loop is OP_SHAPE_TRANSFORM_SPRITE (two corners) or _QUAD (four), with _DUAL for a second matrix and _FOG for fog.
 * Raw .word encodings are VU0 instructions ee-as 2.9 cannot encode (vclipw with a partial dest field, vsqrt Q);
 * each carries its mnemonic in a comment.
 */

#include "ffx/gs_regs.h"
#include "vu0.h"
#include "ffx/model_draw.h"

/* ShapeDrawParams.flags */
enum {
    SHAPE_DRAW_PATH3 = 0x4,          /* send the packet directly over PATH3, without an ordering table */
    SHAPE_DRAW_Z_WRITE = 0x8,        /* clear ZMSK for this packet */
    SHAPE_DRAW_ALPHA_ONLY = 0x10,    /* test the alpha, but not the depth */
    SHAPE_DRAW_MAIN_OT = 0x20,       /* bucket given by the caller, in g_OpOtBucketMain */
    SHAPE_DRAW_FOG_SCALE = 0x400,    /* fog: the first of two curves for the colours, which fade with the distance */
    SHAPE_DRAW_FOG_VALUE = 0x800,    /* fog of the GS on, and the first of two curves for its value */
    SHAPE_DRAW_FOG = SHAPE_DRAW_FOG_SCALE | SHAPE_DRAW_FOG_VALUE
};


#include "op_md_c.h"

#define SHAPE_UV_UNIT (1.0f / 4096.0f) /* 4.12 */
#define SHAPE_RECORD_COLOR 0           /* a record of attributes: the colour, */
#define SHAPE_RECORD_ALPHA 4           /* the two bytes of ALPHA */
#define SHAPE_RECORD_PALETTE 7         /* and the palette offset */
#define SHAPE_RECORD_SIZE 8
#define SHAPE_RECT_VALUES 4            /* u, v, width, height behind the corners of a record of vertices */
#define SHAPE_TEX0_CBP_SHIFT 37

#define OP_VU0_LOAD_CLIP_BOUNDS(clipData) \
    (vu0_regs.vf[12] = vu0m_load(&(clipData)->bounds[0]), vu0_regs.vf[13] = vu0m_load(&(clipData)->bounds[1]), \
     vu0_regs.vf[14] = vu0m_load(&(clipData)->bounds[2]))

static inline void OP_OT_LINK_PACKET(void *table, void *packet, s32 index, s32 qwc)
{
    u32 tag[4] = { 0, 0, 0, 0 };

    tag[0] = DMA_TAG_NEXT(qwc - 1);
    __builtin_memcpy(packet, tag, sizeof(tag));
    opMdLinkPacket((OpChain10 *)table + index, packet, packet);
}

/* point = the 28.4 position (x, y, 0, 1) times matrix, over w. Returns w. */
static inline float opShapeProject(Vu0Vec *point, const Vu0Vec *matrix, const s16 *corner)
{
    float w;

    *point = vu0m_xform(matrix, corner[0] * (1.0f / MD_XYZ_ONE), corner[1] * (1.0f / MD_XYZ_ONE), 0.0f, 1.0f);
    w = point->f[3];
    *point = vu0m_scalev(*point, vu0m_div(1.0f, w), 3);
    return w;
}

/* 7 (sprite) or 14 (quad) quadwords of the packet for each visible shape: TEX0, ALPHA, then texture coordinates, colour
 * and position per corner. Returns the end of the shapes; *drawn = their number.
 * A record of vertices is the corners (28.4) and the texture rectangle (u, v, width, height, 4.12), one of attributes is a
 * colour, two ALPHA bytes and the palette offset.
 * fogCurves: the rows of g_OpFogParam; SHAPE_DRAW_FOG_SCALE and SHAPE_DRAW_FOG_VALUE select one of two curves for the colour
 * and for the fog value, which come from the depth of the first corner.
 * depthMatrix: the projection for z, 0 for the one of x and y. */
static inline u8 *opShapeTransform(const OpShapePacket *shape, const ShapeDrawParams *draw, const s16 *vertices,
                                   const u8 *attributes, u8 *out, u32 *drawn, int corners, const void *depthMatrix,
                                   const Vu0Vec *fogCurves)
{
    const Vu0Vec *bounds = &vu0_regs.vf[12];
    Vu0Vec matrix[4], depthProjection[4], colorScale = vu0m_scalev(opMdBytes(draw->color), 1.0f / MD_COLOR_ONE, 4);
    u64 tex0 = (u64)shape->tex0.value + (((u64)(u16)draw->params.p1 << SHAPE_TEX0_CBP_SHIFT) | (u16)draw->params.p0);
    int remaining, corner;

    vu0m_load4(matrix, EE_GET(void *, draw->matrix));
    if (depthMatrix != 0) {
        vu0m_load4(depthProjection, depthMatrix);
    }
    *drawn = 0;
    for (remaining = shape->count; remaining > 0;
         remaining--, vertices += corners * 2 + SHAPE_RECT_VALUES, attributes += SHAPE_RECORD_SIZE) {
        const s16 *rect = vertices + corners * 2;
        Vu0Vec screen[4], color, uv;
        s32 lastWord[4] = { 0, 0, 0, 0 };
        u32 tag[4] = { 0, 0, 0, 0 };
        float depth = 0.0f, screenZ = 0.0f;

        for (corner = 0; corner < corners; corner++) {
            float cornerDepth = opShapeProject(&screen[corner], matrix, vertices + corner * 2);

            if (corner == 0) {
                depth = cornerDepth;
            }
            if (!(cornerDepth > 0.0f) && (corner == 0 || corners == 4)) {
                break;
            }
            if (depthMatrix != 0) {
                Vu0Vec depthPoint;

                /* The z comes from the second projection. The original uses the one of the first corner for both corners of
                 * a sprite, and the first projection for the last corner of a quad. */
                if (corners == 4 ? corner < 3 : corner == 0) {
                    opShapeProject(&depthPoint, depthProjection, vertices + corner * 2);
                    screenZ = depthPoint.f[2];
                }
                if (corner < 3) {
                    screen[corner].f[2] = screenZ;
                }
            }
        }
        if (corner < corners || opMdOutside(screen, corners, bounds)) {
            continue;
        }

        color = vu0m_mulv(opMdBytes(*(const u32 *)(attributes + SHAPE_RECORD_COLOR)), colorScale, 4);
        if (fogCurves != 0) {
            const Vu0Vec *scaleCurve = &fogCurves[draw->flags & SHAPE_DRAW_FOG_SCALE ? 2 : 4];
            const Vu0Vec *valueCurve = &fogCurves[draw->flags & SHAPE_DRAW_FOG_VALUE ? 1 : 3];

            color = vu0m_scalev(color, opMdLimit(depth * scaleCurve->f[0] + scaleCurve->f[2], scaleCurve->f[3], 0.0f), 4);
            color = vu0m_scalev(color, 1.0f / MD_COLOR_ONE, 4);
            lastWord[0] = vu0m_ftoi(opMdLimit(depth * valueCurve->f[0] + valueCurve->f[3], valueCurve->f[3], valueCurve->f[1]) *
                                    MD_XYZ_ONE);
            lastWord[1] = lastWord[2] = lastWord[3] = lastWord[0];
        }
        if (corners == 4) {
            lastWord[0] |= MD_NO_KICK;
            lastWord[1] |= MD_NO_KICK;
        }
        color = vu0m_ftoiv(color, 0, 4);

        /* TEX0 with the palette offset: the two words are added on their own */
        tag[0] = (u32)tex0;
        tag[1] = (u32)(tex0 >> 32) + ((u32)attributes[SHAPE_RECORD_PALETTE] << (SHAPE_TEX0_CBP_SHIFT - 32));
        vu0m_copy(out, tag);
        tag[0] = attributes[SHAPE_RECORD_ALPHA];
        tag[1] = attributes[SHAPE_RECORD_ALPHA + 1];
        tag[2] = GS_REG_ALPHA_1;
        vu0m_copy(out + MD_QWORD, tag);
        out += 2 * MD_QWORD;
        for (corner = 0; corner < corners; corner++) {
            int right = corners == 4 ? corner & 1 : corner, down = corners == 4 ? corner >> 1 : corner;

            uv = vu0m_vec(rect[0] * SHAPE_UV_UNIT, rect[1] * SHAPE_UV_UNIT, 1.0f, 0.0f);
            uv.f[0] += right ? rect[2] * SHAPE_UV_UNIT : 0.0f;
            uv.f[1] += down ? rect[3] * SHAPE_UV_UNIT : 0.0f;
            vu0m_store(out, uv);
            /* a sprite has one colour, between the two pairs of coordinates */
            if (corners == 4 || corner == 0) {
                vu0m_store(out + MD_QWORD, color);
                out += MD_QWORD;
            }
            screen[corner] = vu0m_ftoiv(screen[corner], MD_XYZ_FRACTION, 3);
            screen[corner].i[3] = lastWord[corner];
            vu0m_store(out + MD_QWORD, screen[corner]);
            out += 2 * MD_QWORD;
        }
        ++*drawn;
    }
    return out;
}
/* The asm also advances vertices and attributes, which the caller does not use again */
#define OP_SHAPE_TRANSFORM(shape, draw, vertices, attributes, out, drawn, corners, depthMatrix, fogCurves) \
    ((out) = opShapeTransform(shape, draw, vertices, attributes, out, &(drawn), corners, depthMatrix, (const Vu0Vec *)(fogCurves)))
/* without a second matrix the first one */
#define OP_SHAPE_DEPTH_MATRIX(draw) EE_GET(const void *, (draw)->secondMatrix != 0 ? (draw)->secondMatrix : (draw)->matrix)
#define OP_SHAPE_TRANSFORM_SPRITE(shape, draw, vertices, attributes, out, drawn) \
    OP_SHAPE_TRANSFORM(shape, draw, vertices, attributes, out, drawn, 2, 0, 0)
#define OP_SHAPE_TRANSFORM_SPRITE_DUAL(shape, draw, vertices, attributes, out, drawn) \
    OP_SHAPE_TRANSFORM(shape, draw, vertices, attributes, out, drawn, 2, OP_SHAPE_DEPTH_MATRIX(draw), 0)
#define OP_SHAPE_TRANSFORM_SPRITE_FOG(shape, draw, vertices, attributes, out, drawn) \
    OP_SHAPE_TRANSFORM(shape, draw, vertices, attributes, out, drawn, 2, OP_SHAPE_DEPTH_MATRIX(draw), &g_OpFogParam)
#define OP_SHAPE_TRANSFORM_QUAD(shape, draw, vertices, attributes, out, drawn) \
    OP_SHAPE_TRANSFORM(shape, draw, vertices, attributes, out, drawn, 4, 0, 0)
#define OP_SHAPE_TRANSFORM_QUAD_DUAL(shape, draw, vertices, attributes, out, drawn) \
    OP_SHAPE_TRANSFORM(shape, draw, vertices, attributes, out, drawn, 4, OP_SHAPE_DEPTH_MATRIX(draw), 0)
#define OP_SHAPE_TRANSFORM_QUAD_FOG(shape, draw, vertices, attributes, out, drawn) \
    OP_SHAPE_TRANSFORM(shape, draw, vertices, attributes, out, drawn, 4, OP_SHAPE_DEPTH_MATRIX(draw), &g_OpFogParam)


#endif /* FFX_OP_SHAPE_VU0_H */
