#include "ffx/dma_channel.h"
#include "ffx/gs_regs.h"
#include "ffx/gs_prim.h"
#include "ffx/gs_values.h"
#include "ovl_qword.h"
#include "mesh_banks.h"
/* Draws the model of a character with its textures, lit and in the fog. The alpha of each vertex depends on a set of
 * spheres (mesh_fade_points_by_spheres): full outside of them, 0 from 5 units inside. Triangles that show their back
 * or lie outside of the picture are left out. See mesh_banks.h for the packets.
 * In the scratchpad stand first the settings of a group (GIF tag, TEX0, ALPHA), for which SETUP_QWC quadwords are
 * kept, and behind them the two banks. A triangle is 10 quadwords: GIF tag and three corners of STQ, RGBAQ, XYZF.
 * The includer defines PACKED_SIGNED_UV when the texture coordinates of the mesh are signed, 4.12; a bank then has
 * 20 triangles in place of 40. */
#include "vu0.h"
#include "vu0_overlay.h"

typedef float Vec[4];
typedef Vec Matrix[4];

#include "p1_overlay.h"
#include "textured_mesh_geometry.h"

typedef struct {
    Vec position, transformed;
    float radius;
    u8 extra[28];
} Influence;

extern int sceGsSyncPath(int, int);
extern void effect_get_fog_params(Vec, int *);
extern void effect_copy_screen_camera_mtx(Matrix, Matrix);
extern void effect_get_light_dir_mtx(Matrix);
extern void vu0_project_points_depth(Matrix, Vec *, Vec *, int, Vec *, Matrix, float *);
extern void mesh_fade_points_by_spheres(float *, Vec *, int, Influence *, int);

#include "textured_mesh_matrix.h"

#ifdef PACKED_SIGNED_UV
#define PACKET_TRIANGLES 20
#else
#define PACKET_TRIANGLES 40
#endif

#define TRIANGLE_QWC 10
/* The packet with the settings; the triangles are in the two banks behind it. */
#define SETUP_PACKET SCRATCHPAD_BANK(0)
#define SETUP_QWC 16

/* The four parts of the packet buffer: points on the screen, points in the world, fog and alpha, one for
 * each vertex. */
typedef struct {
    Vec projected[0x6000];
    Vec worldPoints[0x6000];
    float fog[0xC000];
    float alpha[1]; /* open end */
} InfluenceArena;

#ifdef PACKED_SIGNED_UV

#define FACE_NORMAL OVL_FACE_NORMAL_DST2
#define PUT_STQ(vf, k) OVL_PUT_STQ_S16(vf, p, tri->uv[k])
#define PUT_COLOR(normal) OVL_PUT_LIT_RGBA_COLOR2(p, normal, color)
#else
#define FACE_NORMAL OVL_FACE_NORMAL
#define PUT_STQ(vf, k) \
    st[0] = tri->uv[k][0] * scale; \
    st[1] = tri->uv[k][1] * scale; \
    OVL_PUT_STQ(vf, p, st)
#define PUT_COLOR(normal) OVL_PUT_LIT_RGBA(p, normal, color)
#endif
#define PUT_XYZF(vf, f) OVL_PUT_XYZF_FOG(vf, p, f)

/* One corner: STQ, the base color with its influence alpha lit by the normal, XYZF with the fog of the vertex. */
#define WRITE_VERTEX(vf, k) \
    PUT_STQ(vf, k); \
    p++; \
    color[3] = alpha[tri->vertex[k]]; \
    PUT_COLOR(normals[tri->normal[k]]); \
    p++; \
    PUT_XYZF(vf, fog[tri->vertex[k]]); \
    p++

static inline void face_normal(float *normal, const float *a, const float *b, const float *c)
{
    FACE_NORMAL(normal, a, b, c);
}

/* One centre from the space of the part into the world; the inlined call keeps its own copy of the source. */
static inline void apply_influence(float *dst, float *src, float *m)
{
    OVL_XFORM_POINT_VF26(dst, src, m);
}

void mesh_draw_influence_spheres(P1Chr *chr, MdcHdr *mesh, Matrix model, Matrix normalMatrix, Matrix light,
                                 Influence *influences, int count)
{
    Matrix screen, camera, transform, object, lighting;
    Vec st, color, depth;
    int fogColor[4];
    Vec normal;
    MdcModelEntry *entry;
    DmaChannel *channel;
    Qword *p;
    Qword *packet;
    int i, j, k, used, next;
#ifndef PACKED_SIGNED_UV
    float scale;
#endif
    Submesh *part;
    Group *group;
    Triangle *tri;
    Vec *vertices, *normals, *projected, *worldPoints;
    float *alpha, *fog;
    int facesLeft, side;
    int n;

    sceGsSyncPath(0, 0);
    Ch_TextureLoadImage(chr, -1);
    Ch_TextureLoadClut(chr, -1);
    sceGsSyncPath(0, 0);
    effect_get_fog_params(depth, fogColor);
#ifdef PACKED_SIGNED_UV
    sceGsSyncPath(0, 0);
#endif
    channel = sceDmaGetChan(2);

    /* Once: TEST (alpha above 0, z greater), TEX1, ZBUF, CLAMP and the color of the fog. */
    p = SETUP_PACKET;
    p->q = 0;
    p->w[0] = DMA_TAG_END(6);
    p++;
    p->q = 0;
    p->d[0] = SCE_GIF_SET_TAG(5, 1, 0, 0, 0, 1);
    p->d[1] = GIF_REG_AD;
    p++;
    p->d[0] = SCE_GS_SET_TEST(1, 6, 0, 0, 0, 0, 1, 3);
    p->d[1] = GS_REG_TEST_1;
    p++;
    p->d[0] = SCE_GS_SET_TEX1(1, 0, 1, 0, 0, 0, 0);
    p->d[1] = GS_REG_TEX1_1;
    p++;
    p->d[0] = SCE_GS_SET_ZBUF(0x108, SCE_GS_PSMZ24, 0);
    p->d[1] = GS_REG_ZBUF_1;
    p++;
    p->d[0] = SCE_GS_SET_CLAMP(1, 1, 0, 0, 0, 0);
    p->d[1] = GS_REG_CLAMP_1;
    p++;
    p->d[0] = SCE_GS_SET_FOGCOL(fogColor[0], fogColor[1], fogColor[2]);
    p->d[1] = GS_REG_FOGCOL;
    sceDmaSend(channel, DMA_SCRATCHPAD_CHAIN(SETUP_PACKET));
    sceGsSyncPath(0, 0);

    /* Setup packet: the TEX0 and ALPHA registers follow per group. */
    p = SETUP_PACKET;
    p->q = 0;
    p->w[0] = DMA_TAG_END(3);
    p++;
    p->q = 0;
    p->d[0] = SCE_GIF_SET_TAG(2, 1, 0, 0, 0, 1);
    p->d[1] = GIF_REG_AD;

    /* Prefill both scratchpad banks with the triangle GIF tags. */
    for (j = 0; j < 2; j = next) {
        next = j + 1;
        p = TRIANGLE_BANK(j & 1);
        p++;
        for (k = PACKET_TRIANGLES - 1; k >= 0; k--) {
            p->q = 0;
            p->d[0] = SCE_GIF_SET_TAG(3, 1, 1, SCE_GS_SET_PRIM(GS_PRIM_TRIANGLE, 1, 1, 1, 1, 0, 0, 0, 0), 0, 3);
            p->d[1] = GIF_REGS3(GIF_REG_ST, GIF_REG_RGBAQ, GIF_REG_XYZF2);
            p += TRIANGLE_QWC;
        }
    }

#ifndef PACKED_SIGNED_UV
    scale = 1.0f / 4096.0f;
#endif
    /* the constants of the VU0 blocks: $vf25 the fog, $vf13-$vf16 light to colour, $vf20 and $vf21 the limits of the
     * picture; for each part $vf1-$vf4 to the screen and $vf9-$vf11 normal to light */
    effect_copy_screen_camera_mtx(screen, camera);
    effect_get_light_dir_mtx(lighting);
    st[2] = 1.0f;
    st[3] = 0.0f;
    color[0] = 128.0f;
    color[1] = 128.0f;
    color[2] = 128.0f;
    color[3] = 128.0f;
    VU0_SET_I_255();
    VU0_LQC2(25, 0, depth);
    VU0_SET_GUARD_BAND(20);
    OVL_ZERO_VF21();
    OVL_LOAD_ROWS4(13, 14, 15, 16, light);

    p = TRIANGLE_BANK(0);
    p->q = 0;
    p->w[0] = DMA_TAG_END(PACKET_TRIANGLES * TRIANGLE_QWC);
    projected = Sg_PacketGetPtr();
    packet = TRIANGLE_BANK(0);
    p = TRIANGLE_BANK(0) + 1;
    worldPoints = ((InfluenceArena *)Sg_PacketGetPtr())->worldPoints;
    side = 0;
    used = 0;
    fog = ((InfluenceArena *)Sg_PacketGetPtr())->fog;
    alpha = ((InfluenceArena *)Sg_PacketGetPtr())->alpha;
    /* every part of the model, every group of its triangles */
    for (n = 0, entry = mesh->entries; n < mesh->count; entry++, n++) {
        part = meshPart(entry);
        group = meshGroups(part);
        vertices = meshVertices(part);
        normals = meshNormals(part);
        multiply_matrix(object, model, entry->mat);
        multiply_matrix(transform, camera, object);
        multiply_matrix(transform, screen, transform);
        VU0_LOAD_MATRIX_ROWS(transform);
        vu0_project_points_depth(transform, vertices, projected, part->points, worldPoints, object, fog);
        multiply_matrix(transform, normalMatrix, entry->mat);
        multiply_matrix(transform, lighting, transform);
        OVL_LOAD_ROWS3(9, 10, 11, transform);
        /* the centres of the spheres and the alpha of every vertex */
        for (j = 0; j < count; j++) {
            apply_influence(influences[j].transformed, influences[j].position, (float *)object);
        }
        mesh_fade_points_by_spheres(alpha, worldPoints, part->points, influences, count);
        for (facesLeft = part->faces; facesLeft > 0; facesLeft -= group->count, group = (Group *)tri) {
            /* the settings of the group */
            {
                Qword *q = SETUP_PACKET + 2;
                q->d[0] = ((u64)group->tex0[1] << 32) | group->tex0[0];
                q->d[1] = GS_REG_TEX0_1;
                q = SETUP_PACKET + 3;
                q->d[0] = ((u64)group->alpha[1] << 32) | group->alpha[0];
                q->d[1] = GS_REG_ALPHA_1;
            }
            tri = (Triangle *)(group + 1);
            sceGsSyncPath(0, 0);
            sceDmaSend(channel, DMA_SCRATCHPAD_CHAIN(SETUP_PACKET));
            if (group->kind == 16) {
                for (j = 0; j < group->count; j++, tri++) {
                    face_normal(normal, projected[tri->vertex[0]], projected[tri->vertex[1]],
                                  projected[tri->vertex[2]]);
                    if (normal[2] >= 0.0f) {
                        continue;
                    }
                    {
                        u32 clipped;

                        OVL_OFF_SCREEN(clipped);
                        if (clipped != 0) {
                            continue;
                        }
                    }
                    p++;
                    WRITE_VERTEX(22, 0);
                    WRITE_VERTEX(23, 1);
                    WRITE_VERTEX(24, 2);
                    if (++used >= PACKET_TRIANGLES) {
                        MESH_BANK_SEND_FULL(channel, packet, p, used, side);
                    }
                }
            }
            if (used != 0) {
                MESH_BANK_SEND_REST(channel, packet, p, used, side);
            }
        }
    }
    sceGsSyncPath(0, 0);
}
