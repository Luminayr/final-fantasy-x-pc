/* Draws a model with three passes per triangle: the copy of the picture in place of what is behind it, the model's
 * own texture with the colours of the corners, and a reflection that is chosen by the normals, the camera and a
 * rotation of its own. The last two are added to the picture. externalUV are the texture coordinates of the first
 * pass; 09206 and 09630 make them from the front view of the model (mesh_build_planar_uvs), so a piece of the picture
 * sticks to the model.
 * Unlike its sisters it works with one corner at a time, tests a triangle with sceVu0ClipScreen3 after it is
 * written, and sends each one alone: 36 quadwords and a DMA tag, in one of two banks of the scratchpad by turns. A
 * pass is GIF tag, ALPHA, TEX0 and three corners of STQ, RGBAQ, XYZ2; map, p and reflection stand in the first,
 * second and third of them. The includer defines MESH_EFFECT_TYPE, the type of the scene. */
#include "vu0.h"
#include "three_pass_mesh_state.h"
#include "vu0_overlay.h"
#include "color_modulate.h"
#include "ffx/oef2.h"
#include "ffx/gs_prim.h"
#include "gs_packet.h"

typedef float Vec[4] __attribute__((aligned(16)));
typedef Vec Matrix[4];
typedef struct {
    u32 flags, groups, positions, normals;
    s16 faceCount;
} Mesh;
typedef struct {
    u8 flag;
    s8 kind;
    s16 count;
    u32 unused, tex0[2];
} Group;
typedef struct {
    u8 color[3][4];
    u16 pos[3], pad;
    u16 uv[3][2];
    u16 normal[3], unused;
} Face;
/* Fixed-point XYZ triple; a struct (not s16[3]) so its loads are scheduled ahead of the vector stores. */
typedef struct {
    s16 x, y, z;
} ShortVec;

extern void *effect_camera_get_slot(int);
extern int sceVu0ClipScreen3(Vec, Vec, Vec);
extern MESH_EFFECT_TYPE *g_scene_work;
extern struct Oef2Hdr g_effect_oef2_data;
extern u64 g_GsEnvInitPacket[];

/* One pass: the GIF tag, ALPHA_1, TEX0_1, then the three corners. */
#define PASS_QWC 12
#define PASS_TAG SCE_GIF_SET_TAG(1, 1, 1, SCE_GS_SET_PRIM(GS_PRIM_TRIANGLE, 1, 1, 0, 1, 0, 0, 0, 0), 0, 11)
#define PASS_REGS \
    (GIF_REGS2(GIF_REG_AD, GIF_REG_TEX0_1) | (GIF_REGS_TRIANGLE(GIF_REG_ST, GIF_REG_RGBAQ, GIF_REG_XYZ2) << 8))
#define ADD_TEXTURE SCE_GS_SET_ALPHA(0, 2, 0, 1, 128) /* the texture added to the picture */
/* The copy of the picture, made by effect_gs_copy_fb_to_vram_d00 before. */
#define PICTURE_TEXTURE SCE_GS_SET_TEX0(0x1A00, 8, SCE_GS_PSMCT16S, 9, 9, 1, 0, 0, 0, 0, 0, 0)

/* out = m * in, optionally divided by its w. */
static inline void transform(Vec out, Matrix m, Vec in, int project)
{
    if (project) {
        OVL_PROJECT_POINT(out, m, in);
    } else {
        OVL_APPLY_MATRIX(out, m, in);
    }
}

/* STQ: the texture coordinates divided by the clip w; returns the next quadword. */
static inline Qword *stq(Qword *out, Vec st, float w)
{
    OVL_DIV_XYZ(out, st, w);
    return out + 1;
}

static inline void copy_qword(void *dst, void *src)
{
    MMI_COPY_VEC_A3(dst, src);
}

static inline void face_normal(float *normal, float *a, float *b, float *c)
{
    OVL_FACE_NORMAL(normal, a, b, c);
}

/* One corner: STQ of each pass, the face color (pass 2) shared by the other two passes with their own alpha,
 * then the shared XYZ2. A plain block (not do/while) so CSE shares the reflection alpha across corners. */
/* X and Y as 12.4 numbers, Z and W as integers (vftoi4.xy, vftoi0.zw) */
static __inline__ void screen_vertex(void *out, const float *projected)
{
    Vu0Vec v = vu0m_load(projected), fixed = vu0m_ftoiv(v, 4, 2), whole = vu0m_ftoiv(v, 0, 4);

    fixed.i[2] = whole.i[2];
    fixed.i[3] = whole.i[3];
    vu0m_store(out, fixed);
}

#define VERTEX(k)                                                                                  \
    {                                                                                              \
        position[0] = positions[face->pos[k]].x;                                                   \
        position[1] = positions[face->pos[k]].y;                                                   \
        position[2] = positions[face->pos[k]].z;                                                   \
        transform(projected[k], matrix, position, 1);                                              \
        st[0] = face->uv[k][0] * (1.f / 4096.f);                                                   \
        st[1] = face->uv[k][1] * (1.f / 4096.f);                                                   \
        p = stq(p, st, projected[k][3]);                                                           \
        /* the normals are signed with 12 bits behind the point */                                 \
        normal[0] = normals[face->normal[k]].x * (1.f / 4096.f);                                   \
        normal[1] = normals[face->normal[k]].y * (1.f / 4096.f);                                   \
        normal[2] = normals[face->normal[k]].z * (1.f / 4096.f);                                   \
        transform(st, axis, normal, 0);                                                            \
        st[0] = (*externalUV)[0];                                                                  \
        st[1] = (*externalUV)[1];                                                                  \
        externalUV++;                                                                              \
        st[2] = 1;                                                                                 \
        stq(map, st, projected[k][3]);                                                             \
        map++;                                                                                     \
        transform(st, env, normal, 0);                                                             \
        st[0] = (st[0] + 1.f) * .5f;                                                               \
        st[1] = (st[1] + 1.f) * .5f;                                                               \
        st[2] = 1;                                                                                 \
        stq(reflection, st, projected[k][3]);                                                      \
        reflection++;                                                                              \
        p->w[0] = face->color[k][0];                                                               \
        p->w[1] = face->color[k][1];                                                               \
        p->w[2] = face->color[k][2];                                                               \
        p->w[3] = modulate(face->color[k][3], alpha, 128);                                         \
        copy_qword(map, p);                                                                        \
        map->w[3] = 128;                                                                           \
        copy_qword(reflection, p);                                                                 \
        reflection->w[3] = modulate(128, reflectionAlpha, 128);                                    \
        map++;                                                                                     \
        p++;                                                                                       \
        reflection++;                                                                              \
        screen_vertex(p, projected[k]);                                                            \
        copy_qword(map, p);                                                                        \
        copy_qword(reflection, p);                                                                 \
        p++;                                                                                       \
        map++;                                                                                     \
        reflection++;                                                                              \
    }

void mesh_draw_three_pass(Mesh *mesh, Matrix matrix, Vec *externalUV, int alpha, int blend, int reflectionAlpha)
{
    Matrix axis, env, view;
    Vec projected[3], faceNormal, position, normal, st;
    Qword *p = GS_PACKET;
    Qword *map, *reflection;
    void *camera;
    DmaChannel *ch;
    Group *g;
    Qword *base;
    Face *face;
    ShortVec *positions, *normals;
    MESH_EFFECT_TYPE *fx;
    u64 tex;
    int left, j;
    u32 flags;
    u64 wide;
    /* DEBT(FAKE): the cull of the sister renderers (draw_two_pass_mesh, 09517), switched off. No code is left of
     * it; the vector on the stack and the number of instructions that gcse saw speak for it, its exact text is a
     * guess. */
    int cull = 0;

    sceGsSyncPath(0, 0);
    ch = sceDmaGetChan(2);
    flags = mesh->flags;
    /* every pixel with an alpha above 0 is drawn and writes Z, whatever is in front of it; alpha 128 for the texels of
     * 16-bit textures, 0 for black ones without the alpha bit */
    GS_PACKET_BEGIN(p, 4);
    GS_PACKET_ADD(p, SCE_GS_SET_TEST(1, 6, 0, 0, 0, 0, 1, 1), GS_REG_TEST_1);
    GS_PACKET_ADD(p, SCE_GS_SET_ZBUF(0x108, SCE_GS_PSMZ24, 0), GS_REG_ZBUF_1);
    GS_PACKET_ADD(p, flags & 4 ? 0 : SCE_GS_SET_CLAMP(1, 1, 0, 0, 0, 0), GS_REG_CLAMP_1);
    GS_PACKET_ADD(p, SCE_GS_SET_TEXA(128, 1, 128), GS_REG_TEXA);
    GS_PACKET_SEND(ch);

    g = (Group *)((u8 *)mesh + mesh->groups);
    positions = (ShortVec *)((u8 *)mesh + mesh->positions);
    normals = (ShortVec *)((u8 *)mesh + mesh->normals);
    /* Retail assigns the normal XYZ lanes only. Its rotation matrices have zero translation. */
    fx = g_scene_work;
    st[2] = 1;
    position[3] = 1;
    st[3] = 0;
    sceVu0UnitMatrix(axis);
    sceVu0RotMatrix(axis, axis, fx->mesh.rotation.vectors.axis);
    camera = effect_camera_get_slot(0);
    sceVu0UnitMatrix(env);
    sceVu0RotMatrix(env, env, fx->mesh.rotation.vectors.reflection);
    sceVu0CopyMatrix(view, camera);
    view[3][0] = 0;
    view[3][1] = 0;
    view[3][2] = 0;
    sceVu0MulMatrix(env, env, view);
    for (left = mesh->faceCount; left > 0; left -= g->count, g = (Group *)face) {
        face = (Face *)(g + 1);
        tex = ((u64)g->tex0[1] << 32) | g->tex0[0];
        /* Bank parity restarts per group and counts culled triangles as well. */
        if (g->kind == 3) {
            for (j = 0; j < g->count; j++, face++) {
                /* Widened per triangle: GCSE then keeps the 64-bit blend unshifted across the loop. */
                wide = blend;
                p = SCRATCHPAD_BANK(j & 1);
                base = p;
                p->q = 0;
                p->w[0] = DMA_TAG_END(3 * PASS_QWC);
                p++;
                map = p;
                p += PASS_QWC;
                p->q = 0;
                p->d[0] = PASS_TAG;
                p->d[1] = PASS_REGS;
                reflection = p + PASS_QWC;
                p++;
                p->d[0] = ADD_TEXTURE;
                p->d[1] = GS_REG_ALPHA_1;
                p++;
                p->d[0] = tex;
                p++;
                map->q = 0;
                map->d[0] = PASS_TAG;
                map->d[1] = PASS_REGS;
                map++;
                map->d[0] = SCE_GS_SET_ALPHA(0, 1, 2, 1, wide);
                map->d[1] = GS_REG_ALPHA_1;
                map++;
                map->d[0] = PICTURE_TEXTURE;
                map++;
                reflection->q = 0;
                reflection->d[0] = PASS_TAG;
                reflection->d[1] = PASS_REGS;
                reflection++;
                reflection->d[0] = ADD_TEXTURE;
                reflection->d[1] = GS_REG_ALPHA_1;
                reflection++;
                reflection->d[0] = *(u64 *)op_oef2_a_get(&g_effect_oef2_data, OEF2_TABLE_TEXTURES, 14);
                reflection++;
                VERTEX(0)
                VERTEX(1)
                VERTEX(2)
                if (cull) {
                    face_normal(faceNormal, projected[0], projected[1], projected[2]);
                    if (faceNormal[2] > 0.0f) {
                        continue;
                    }
                    {
                        u32 clipped;

                        OVL_OFF_SCREEN(clipped);
                        if (clipped != 0) {
                            continue;
                        }
                    }
                }
                if (!sceVu0ClipScreen3(projected[0], projected[1], projected[2])) {
                    sceGsSyncPath(0, 0);
                    sceDmaSend(ch, DMA_SCRATCHPAD_CHAIN(base));
                }
            }
        }
    }
    sceGsSyncPath(0, 0);

    /* the depth settings of the game again */
    GS_PACKET_BEGIN(p, 2);
    GS_PACKET_ADD(p, g_GsEnvInitPacket[GS_ENV_TEST], GS_REG_TEST_1);
    GS_PACKET_ADD(p, g_GsEnvInitPacket[GS_ENV_ZBUF], GS_REG_ZBUF_1);
    GS_PACKET_SEND(ch);
}
