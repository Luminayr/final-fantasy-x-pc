#ifndef FFX_OVL_P1_MD_VU0_H
#define FFX_OVL_P1_MD_VU0_H

#include "ffx/dma_channel.h"
#include "vu0.h"

/* Reconstructed VU0/MMI & GIF-DMA macros for the shared p1 battle-effect model renderers.
 * Raw .word encodings are VU0 instructions ee-as 2.9 cannot encode (vclipw with partial dest field);
 * each carries its mnemonic in a comment.
 */

typedef struct {
    u32 flags;
    s32 prim_off;
    s32 vtx_off;
    s32 nrm_off;
    u16 pad10;
    s16 vtx_cnt;
    s16 nrm_cnt;
    u8 alpha_lo;
    u8 alpha_hi;
} P1MdOmd;

typedef struct {
    u32 pad00;
    u8 *vtx_base;
    union {
        s16 half;
        struct {
            u8 lo;
            u8 hi;
        } b;
    } alpha;
    u16 pad0A;
    u16 tex_off_lo;
    u16 tex_off_hi;
    s32 uv_u;
    s32 uv_v;
    u32 color;
    u8 ambient[0x0C];
    void *m1;
    void *m2;
    u8 pad30[8];
    u8 *vtx_src;
    u8 *nrm_src;
    u8 pad40[0x0C];
    u8 fog_alpha;
    u8 pad4D[3];
} P1MdReq;

typedef struct {
    u8 pad00;
    s8 type;
    s16 tri_cnt;
    u32 color;
    u32 tex0_lo;
    u32 tex0_hi;
    u8 pad10[0x10];
} P1MdPrim;

typedef struct {
    u8 pad000[0x100];         /* 0x000 */
    unsigned long long dma_tag;    /* 0x100 */
    unsigned long long dma_pad;    /* 0x108 */
    unsigned long long state_tag;  /* 0x110 */
    unsigned long long state_regs; /* 0x118 */
    u32 tex0_lo;              /* 0x120 */
    u32 tex0_hi;              /* 0x124 */
    unsigned long long tex0_reg;   /* 0x128 */
    u32 alpha_lo;             /* 0x130 */
    u32 alpha_hi;             /* 0x134 */
    unsigned long long alpha_reg;  /* 0x138 */
    u_long128 envEntry;       /* 0x140 copied from the drawing environment */
    unsigned long long clamp_val;  /* 0x150 */
    unsigned long long clamp_reg;  /* 0x158 */
    u8 pad160[0x80];          /* 0x160 */
    unsigned long long tag1;       /* 0x1E0 */
    unsigned long long reglist1;   /* 0x1E8 */
    unsigned long long tag0;       /* 0x1F0 */
    unsigned long long reglist0;   /* 0x1F8 */
    u8 pad200[0xC0];          /* 0x200 */
    u8 mtx_dst[0x20];         /* 0x2C0 */
    u32 prim_col[4];          /* 0x2E0 */
    u8 pad2F0[0x10];          /* 0x2F0 */
    P1MdReq req;              /* 0x300 */
    u8 pad350[0x40];          /* 0x350 */
    u8 *nrm_buf;              /* 0x390 */
    u8 *vtx_buf;              /* 0x394 */
    u8 pad398[0x68];          /* 0x398 */
    u8 *uv_buf;               /* 0x400 */
    u8 pad404[0x0C];          /* 0x404 */
    u8 pad410[4];             /* 0x410 */
    float fadeMaxY;         /* 0x414 beyond this the weight of a vertex goes down */
    float fadeMaxZ;         /* 0x418 */
    u8 pad41C[8];             /* 0x41C */
    float fadeSlopeY;          /* 0x424 */
    float fadeSlopeZ;          /* 0x428 */
    u32 pad42C;               /* 0x42C */
    u16 lastFading;           /* 0x430 index of the last vertex that is partly faded */
} P1MdSpr;

/* The same slots in the renderer that fades around one height */
typedef struct {
    u8 pad000[0x410];         /* 0x000 */
    float lower;              /* 0x410 */
    float center;             /* 0x414 */
    float upper;              /* 0x418 */
    u32 pad41C;               /* 0x41C */
    float slope;              /* 0x420 */
    u32 pad424;               /* 0x424 */
    float halfHeight;         /* 0x428 */
} P1MdHeightFade;
#define P1_MD_HEIGHT_FADE(spr) ((P1MdHeightFade *)(spr))

typedef struct {
    u8 pad000[0x120];         /* 0x000 */
    unsigned long long tex0;       /* 0x120 */
    u8 pad128[0xB8];          /* 0x128 */
    s32 tri_stat;             /* 0x1E0 */
    u8 pad1E4[0x0C];          /* 0x1E4 */
    unsigned long long tag0;       /* 0x1F0 */
    unsigned long long reglist0;   /* 0x1F8 */
    u8 pad200[0x190];         /* 0x200 */
    u8 *nrm_buf;              /* 0x390 */
    u8 *vtx_buf;              /* 0x394 */
    u8 pad398[0x68];          /* 0x398 */
    u8 *uv_buf;               /* 0x400 */
} P1MdSprTex;

typedef struct {
    u8 pad000[0x120];         /* 0x000 */
    u32 tex0_lo;              /* 0x120 */
    u32 tex0_hi;              /* 0x124 */
    u8 pad128[0xB8];          /* 0x128 */
    unsigned long long tag1;       /* 0x1E0 */
    unsigned long long reglist1;   /* 0x1E8 */
    unsigned long long tag0;       /* 0x1F0 */
    unsigned long long reglist0;   /* 0x1F8 */
    u8 pad200[0x190];         /* 0x200 */
    u8 *nrm_buf;              /* 0x390 */
    u8 *vtx_buf;              /* 0x394 */
    u8 pad398[0x68];          /* 0x398 */
    u8 *uv_buf;               /* 0x400 */
    u8 pad404[0x1C];          /* 0x404 */
    u32 pieceIndex;           /* 0x420 address of the piece number of every face: -1 whole, -2 gone */
    s32 face;                 /* 0x424 number of the next face */
    u8 pad428[8];             /* 0x428 */
    uptr pieces;              /* 0x430 address of the state of the pieces, for the drawing block */
} P1MdSprExt;

/* The registers that a drawing block saves */
typedef struct {
    u8 pad000[0x3D0];         /* 0x000 */
    u_long128 s2;             /* 0x3D0 */
    u_long128 s1;             /* 0x3E0 */
    u_long128 s0;             /* 0x3F0 */
} P1MdSavedRegs;
#define P1_MD_SAVED(spr) ((P1MdSavedRegs *)(spr))

/* Corners of the box around a model */
typedef struct {
    float min[4];
    float max[4];
} P1MdBounds;

/* A model that breaks into pieces */
typedef struct {
    u8 pad00[0x0C];
    u32 pieceIndex;           /* address of the piece number of every face */
    u8 pad10[0x20];
    u8 pieces[1];             /* 0x60 bytes each */
} P1MdBreakState;

/* The start of an Oef2Texture */
typedef struct {
    unsigned long long tex0;
    u16 pad08;
    u8 width16;               /* size / 16 */
    u8 height16;
} P1MdEnvTexture;

typedef struct {
    u_long128 entries[4];
} P1MdEnv;

/* These are copies of the macros in src/game/op/op_md_vu0.h that the overlays carry, and variants of them:
 *   P1_MD_DRAW_TRIS_REFLECTION_FOG   lit triangles with a reflection map; vertices 1 << vtx_shift bytes apart
 *   P1_MD_DRAW_TRIS_REFLECTION   the same without light
 *   P1_MD_DRAW_TRIS_WEIGHT_FADE_VTX16   lit triangles that fade by the weights of their vertices (spr->uv_buf)
 *   P1_MD_DRAW_TRIS_WEIGHT_FADE   and with the colour of the group and fog
 *   P1_MD_DRAW_TRIS_DISSOLVE_VTX16   lit triangles that can be broken: per face an index into the pieces, -1 = whole, -2 = gone
 *   P1_MD_DRAW_TRIS_DISSOLVE   and with fog
 *   P1_MD_TRANSFORM_VERTS_5E50   projects the vertices, their weights go down with the height and the distance
 *   P1_MD_TRANSFORM_VERTS_5F98   and with fog */
#include "vu0_overlay.h"
#include "../../../src/game/op/op_md_c.h"

enum {
    P1_MD_LIT = 0x1,        /* light colours per normal */
    P1_MD_PRIM_COLOR = 0x2, /* colour of the group, else 0x80 */
    P1_MD_FADE = 0x4,       /* table[vertex].x scales the colour */
    P1_MD_ENV = 0x8,        /* table[normal] = texture coordinates of the reflection map */
    P1_MD_FOG = 0x10,       /* the vertices are 0x20 bytes, with the fog value in the last word */
};

/* The pieces of a model that breaks */
typedef struct {
    const s16 *index; /* per face: the piece, -1 = not broken, -2 = not drawn */
    s32 *face;        /* number of the next face */
    const u8 *pieces; /* 0x60 bytes each, the last halfword is the alpha, 4.12 */
} P1MdPieces;

/* The packet of one face behind out, unless it is not visible. Returns the end of the packet, or 0. */
static inline u8 *p1MdWriteFace(u8 *out, const u8 *record, const ModelRenderScratch *scratch, const u8 *vertices, int shift,
                                const Vu0Vec *lights, const Vu0Vec *table, const u8 *piece, int form)
{
    Vu0Vec p[3];
    OpMdFace face;
    int k;

    opMdReadFace(record, MD_FLAT, &face);
    for (k = 0; k < 3; k++) {
        p[k] = vu0m_load(vertices + (face.v[k] << shift));
    }
    if ((piece == 0 && opMdBackFace(scratch, MD_CLOCKWISE, p)) || opMdOutside(p, 3, &vu0_regs.vf[27])) {
        return 0;
    }
    for (k = 0; k < 3; k++, out += 0x30) {
        Vu0Vec color = form & P1_MD_PRIM_COLOR ? vu0m_load(&scratch->adTag) : opMdBytes(0x80808080U);
        Vu0Vec scale = vu0m_load(&scratch->state.shading.color);
        Vu0Vec uv = opMdFaceUv(scratch, 0, &face, k, 1), xyz = vu0m_ftoiv(p[k], 4, 3);

        if (form & P1_MD_LIT) {
            color = vu0m_mulv(color, vu0m_load(&lights[face.n[k]]), 3);
        }
        if (piece != 0) {
            u16 alpha;

            __builtin_memcpy(&alpha, piece + 0x5E, sizeof(alpha));
            scale.f[3] = alpha / 4096.0f;
        }
        color = vu0m_addv(vu0m_mulv(color, scale, 4), vu0m_load(&scratch->state.shading.specular), 4);
        if (form & P1_MD_FADE) {
            color = vu0m_scalev(color, vu0m_load(&table[face.v[k]]).f[0], 4);
        }
        color = vu0m_clampv(color, 0.0f, 255.0f, 4);
        if (!(form & P1_MD_FADE) && color.f[3] < 1.0f) {
            color.f[3] = 1.0f;
        }
        xyz.i[3] = 0;
        if (form & P1_MD_ENV) {
            uv = vu0m_load(&table[face.n[k]]);
            uv.i[0] += scratch->state.shading.uvScroll[0];
            uv.i[1] += scratch->state.shading.uvScroll[1];
            uv.i[2] = 0x1000 + scratch->state.shading.uvScroll[2];
            uv.i[3] = 0;
            uv = vu0m_itofv(uv, 12, 3);
            xyz.i[2] += 0x4000;
        }
        if (form & P1_MD_FOG) {
            __builtin_memcpy(&xyz.i[3], vertices + (face.v[k] << shift) + 0x1C, sizeof(s32));
        }
        vu0m_store(out, vu0m_scalev(uv, p[k].f[3], 3));
        vu0m_store(out + 0x10, vu0m_ftoiv(color, 0, 4));
        vu0m_store(out + 0x20, xyz);
    }
    return out;
}

/* Draws the faces of one group, up to eight per packet. The two packet buffers are at 0x800 and 0x1000 of the scratchpad
 * block. Returns the record behind the last face. */
static inline const void *p1MdDrawTriangles(const void *records, s32 count, const void *vertices, int shift, const void *lights,
                                            void *spr, const void *table, const P1MdPieces *pieces, int form)
{
    ModelRenderScratch *scratch = spr;
    const u8 *record = records;
    int buffer = 0;

    while (count > 0) {
        u8 *packet, *out;
        int faces = 0;

        buffer ^= 1;
        packet = (u8 *)spr + 0x800 + buffer * 0x800;
        vu0m_copy(packet + 0x10, &scratch->primitiveTag);
        out = packet + 0x20;
        do {
            const u8 *piece = 0;
            u8 *end = 0;
            int index = -1;

            if (pieces != 0) {
                index = pieces->index[*pieces->face];
                *pieces->face = (*pieces->face & ~0xFFFF) | ((*pieces->face + 1) & 0xFFFF);
                if (index >= 0) {
                    piece = pieces->pieces + index * 0x60;
                }
            }
            if (index != -2) {
                end = p1MdWriteFace(out, record, scratch, vertices, shift, lights, table, piece, form);
            }
            if (end != 0) {
                out = end;
                faces++;
            }
            record += sizeof(OmdFlatTriangle);
            count--;
        } while (faces < 8 && count > 0);
        if (form & P1_MD_ENV) {
            scratch->triangles += faces;
        }
        if (faces != 0) {
            u32 control = opMdWaitDma(DMA_GIF_CHANNEL);
            u32 tag = 0x70000000 | ((packet[0x17] >> 4) * faces + 1);

            packet[0x10] = faces;
            vu0m_zero(packet, 16);
            __builtin_memcpy(packet, &tag, sizeof(tag));
            opMdStartGif(packet, control);
        }
    }
    return record;
}

/* 1 up to the limit, then it goes down to 0 */
static inline float p1MdWeight(float v, float limit, float slope)
{
    float weight = v <= limit ? 1.0f : 1.0f + (limit - v) * slope;

    return weight <= 0.0f ? 0.0f : weight;
}

/* The transform without a second matrix. weights[i].x = the product of the weights of the height y and the distance z in the
 * space of localMatrix; *last = the last vertex that is on one of the slopes. fog: the curve, for vertices of 0x20 bytes. */
static inline void p1MdTransformFaded(const P1MdOmd *omd, OpMdDrawReq *req, void *vertices, Vu0Vec *weights, u16 *last,
                                      float maxY, float maxZ, float slopeY, float slopeZ, const Vu0Vec *fog)
{
    Vu0Vec matrix[4], local[4];
    u8 *out = vertices;
    int i;

    vu0m_load4(matrix, EE_GET(const void *, req->matrix));
    vu0m_load4(local, EE_GET(const void *, req->localMatrix));
    *last = 0;
    req->secondMatrix = req->matrix;
    for (i = 0; i < (u16)omd->vtx_cnt; i++, out += fog != 0 ? 0x20 : 0x10) {
        Vu0Vec v = opMdPoint(EE_GET(const void *, req->geometry.points), i, 0);
        Vu0Vec p = vu0m_xform(local, v.f[0], v.f[1], v.f[2], v.f[3]);
        float y = p1MdWeight(p.f[1], maxY, slopeY), z = p1MdWeight(p.f[2], maxZ, slopeZ);

        if ((p.f[1] > maxY && y > 0.0f) || (p.f[2] > maxZ && z > 0.0f)) {
            *last = i;
        }
        weights[i].f[0] = z * y;
        p = vu0m_xform(matrix, v.f[0], v.f[1], v.f[2], v.f[3]);
        if (!(p.f[3] > 0.0f)) {
            vu0m_unit_w(out);
            continue;
        }
        if (fog != 0) {
            s32 value = vu0m_ftoi(opMdLimit(p.f[3] * fog->f[0] + fog->f[3], fog->f[3], fog->f[1]) * 16.0f);

            __builtin_memcpy(out + 0x1C, &value, sizeof(value));
        }
        vu0m_store(out, ovl_perspective(p));
    }
}

#define P1_MD_STORE_COLOR(color, spr) (OP_MD_UNPACK_COLOR(color), OP_MD_STORE_COLOR(spr))
#define dmaWaitGif() OP_MD_WAIT_GIF_DMA()
#define P1_MD_INIT_FOG_SPECULAR(spec_ptr, alpha, fog_val, spr) OP_MD_INIT_FOG_SPECULAR(spec_ptr, alpha, fog_val, spr)
#define P1_MD_LOAD_CLIP_BOUNDS(clip_tab) OP_MD_LOAD_CLIP_BOUNDS(clip_tab)
#define P1_MD_UNPACK_PRIM_COLOR(prim, spr) OP_MD_UNPACK_PRIM_COLOR(prim, spr)
#define P1_MD_UV_SCROLL_AND_KICK_STATE(spr, uv_tab, uv_u, uv_v) \
    OP_MD_ENV_UV_SCROLL_AND_KICK(spr, (const u32 *)(uv_tab), uv_u, uv_v)
#define P1_MD_UNPACK_AMBIENT_COLOR(amb_ptr, spr) OP_MD_UNPACK_SPECULAR(amb_ptr, spr)
#define P1_MD_TRANSFORM_VERTS_NOFOG(omd, req, spr) OP_MD_TRANSFORM_VERTS_DUAL((const OmdH *)(omd), req, spr)
#define P1_MD_COPY_QW(dst, src) vu0m_copy(dst, src)
#define P1_MD_ZERO_QW(off, base) MMI_SQ_ZERO(off, base)
#define P1_MD_KICK_STATE(spr) OP_MD_KICK_STATE(spr)

#define P1_MD_RUN(prim, count, vtx, shift, nrm, spr, pieces, form) \
    ((prim) = (void *)(uptr)p1MdDrawTriangles(prim, count, vtx, shift, nrm, spr, (const Vu0Vec *)(spr)->uv_buf, pieces, form), \
     (count) = 0)
#define P1_MD_DRAW_TRIS_REFLECTION_FOG(prim, count, vtx_buf, nrm_buf, spr, vtx_shift) \
    P1_MD_RUN(prim, count, vtx_buf, (vtx_shift)[0] - '0', nrm_buf, spr, 0, P1_MD_LIT | P1_MD_ENV)
#define P1_MD_DRAW_TRIS_REFLECTION(prim, count, vtx_buf, nrm_buf, spr, vtx_shift) \
    ((void)(nrm_buf), P1_MD_RUN(prim, count, vtx_buf, (vtx_shift)[0] - '0', 0, spr, 0, P1_MD_ENV))
#define P1_MD_DRAW_TRIS_WEIGHT_FADE_VTX16(prim, count, vtx_buf, nrm_buf, spr) \
    P1_MD_RUN(prim, count, vtx_buf, 4, nrm_buf, spr, 0, P1_MD_LIT | P1_MD_FADE)
#define P1_MD_DRAW_TRIS_WEIGHT_FADE(prim, count, vtx_buf, nrm_buf, spr) \
    P1_MD_RUN(prim, count, vtx_buf, 5, nrm_buf, spr, 0, P1_MD_LIT | P1_MD_FADE | P1_MD_PRIM_COLOR | P1_MD_FOG)
#define P1_MD_DRAW_BREAKING(prim, count, vtx, shift, nrm, spr, form) \
    do { \
        P1MdPieces _pieces; \
        _pieces.index = (const s16 *)(uptr)(spr)->pieceIndex; \
        _pieces.face = &(spr)->face; \
        _pieces.pieces = (u8 *)(spr)->pieces; \
        P1_MD_RUN(prim, count, vtx, shift, nrm, spr, &_pieces, form); \
    } while (0)
#define P1_MD_DRAW_TRIS_DISSOLVE_VTX16(prim, count, vtx_buf, nrm_buf, spr) \
    P1_MD_DRAW_BREAKING(prim, count, vtx_buf, 4, nrm_buf, spr, P1_MD_LIT | P1_MD_PRIM_COLOR)
#define P1_MD_DRAW_TRIS_DISSOLVE(prim, count, vtx_buf, nrm_buf, spr, tail_branch) \
    P1_MD_DRAW_BREAKING(prim, count, vtx_buf, 5, nrm_buf, spr, P1_MD_LIT | P1_MD_PRIM_COLOR | P1_MD_FOG)

#define P1_MD_TRANSFORM_FADED(omd, req, spr, fog) \
    p1MdTransformFaded(omd, (OpMdDrawReq *)(req), (spr)->vtx_buf, (Vu0Vec *)(spr)->uv_buf, &(spr)->lastFading, \
                       (spr)->fadeMaxY, (spr)->fadeMaxZ, (spr)->fadeSlopeY, (spr)->fadeSlopeZ, fog)
#define P1_MD_TRANSFORM_VERTS_5E50(omd, req, spr) P1_MD_TRANSFORM_FADED(omd, req, spr, 0)
#define P1_MD_TRANSFORM_VERTS_5F98(omd, req, spr) \
    do { \
        extern u8 g_OpFogParam[]; \
        P1_MD_TRANSFORM_FADED(omd, req, spr, (const Vu0Vec *)g_OpFogParam + 1); \
    } while (0)

#endif
