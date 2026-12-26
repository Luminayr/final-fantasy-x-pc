/* Draws one part of a model twice, as a reflection added to the picture. The first pass chooses the place in the texture by the direction
 * from the origin of the model to the vertex and shades it by the length of the lit normal, the second takes another texture by the
 * squared view-space normal. See mesh_banks.h for the packets.
 * A triangle is 21 quadwords: GIF tag; TEX0 and three corners of STQ, RGBAQ, XYZF for each pass. */
#include "vu0.h"
#include "vu0_overlay.h"

typedef float Vec[4];
typedef Vec Matrix[4];

#include "../../textured_mesh_geometry.h"

struct Oef2Hdr;
extern struct Oef2Hdr g_effect_oef2_data;
extern void effect_copy_screen_camera_mtx(Matrix, Matrix);
extern void vu0_project_points(Vec *, Vec *, int);

#include "../../textured_mesh_matrix.h"
#include "ffx/gs_prim.h"
#include "gs_packet.h"
#include "mesh_banks.h"

#include "ffx/oef2.h"

#define PACKET_TRIANGLES 20
#define TRIANGLE_QWC 21
#define SETUP_QWC 0

#define WRITE_VERTEX(vf, k) \
    VU0_LQC2(18, 0, normals[tri->normal[k]]); \
    OVL_ENV_DIRECTION(tmp, vertices[tri->vertex[k]]); \
    OVL_NORMALIZE_VF29(tmp); \
    OVL_PUT_ENV_CORNER(vf, p, tmp); \
    p += 2; \
    OVL_PUT_XYZF_AND(vf, p, 160); \
    p++

static inline void copy_qword(void *dst, void *src)
{
    MMI_COPY_VEC_A3(dst, src);
}

void zanmato_draw_blade_reflection(struct Chr *chr, Entry *entry, Matrix normalMatrix, Matrix model, Matrix envMatrix,
                   Matrix texture, u64 tex0, int alpha, float shade)
{
    Matrix view, screen, camera, transform;
    Vec v, scale, tmp;
    u32 color[4];
    Vec normal;
    DmaChannel *channel;
    Vec *vertices, *normals, *projected;
    Qword *p;
    Qword *packet;
    u64 tex;
    int j, k, facesLeft, side, used, next;
    int bank = 0;
    float *row2, *origin;
    Submesh *part;
    Group *group;
    Triangle *tri;

    sceGsSyncPath(0, 0);
    channel = sceDmaGetChan(2);

    /* Setup packet: ALPHA and the first texture. */
    GS_PACKET_BEGIN(p, 2);
    GS_PACKET_ADD(p, SCE_GS_SET_ALPHA(0, 2, 0, 1, 128), GS_REG_ALPHA_1);
    GS_PACKET_ADD(p, tex0, GS_REG_TEX0_1);
    GS_PACKET_SEND(channel);

    color[0] = 128;
    color[1] = 128;
    color[2] = 128;
    color[3] = (int)(alpha << 7) / (int)color[2];
    tex = *(u64 *)op_oef2_a_get(&g_effect_oef2_data, OEF2_TABLE_TEXTURES, 5);

    /* Prefill both scratchpad banks with 20 two-pass triangle packets. */
    for (; bank < 2; bank = next) {
        /* Loop-invariant: hoisted out of the prefill loop, after the second model row. */
        row2 = model[2];
        origin = model[3];
        next = bank + 1;
        p = TRIANGLE_BANK(bank & 1);
        MESH_BANK_BEGIN(p);
        for (k = PACKET_TRIANGLES - 1; k >= 0; k--) {
            p->q = 0;
            p->d[0] = SCE_GIF_SET_TAG(2, 1, 1, SCE_GS_SET_PRIM(GS_PRIM_TRIANGLE, 1, 1, 0, 1, 0, 0, 0, 0), 0, 10);
            p->d[1] = GIF_REG_TEX0_1 | (GIF_REGS_TRIANGLE(GIF_REG_ST, GIF_REG_RGBAQ, GIF_REG_XYZF2) << 4);
            p++;
            p->d[0] = tex0;
            p->d[1] = GS_REG_TEX0_1;
            p++;
            copy_qword(&p[1], color);
            copy_qword(&p[4], color);
            copy_qword(&p[7], color);
            p += 9;
            p->d[0] = tex;
            p->d[1] = GS_REG_TEX0_1;
            p++;
            copy_qword(&p[1], color);
            copy_qword(&p[4], color);
            copy_qword(&p[7], color);
            p += 9;
        }
    }

    side = 0;
    sceVu0UnitMatrix(view);
    used = 0;
    effect_copy_screen_camera_mtx(screen, camera);
    v[0] = 1.0f;
    v[1] = 1.0f;
    v[2] = 1.0f;
    v[3] = 0.0f;
    scale[0] = 2.0f;
    scale[1] = 2.0f;
    scale[2] = 0.0f;
    scale[3] = 0.0f;
    VU0_SET_I_255();
    OVL_ZERO_VF21_LOAD_2(25, v, 16, scale);
    VU0_SET_GUARD_BAND(20);

    packet = GS_PACKET;
    p = GS_PACKET + 1;
    part = entry->submesh;
    group = meshGroups(part);
    vertices = meshVertices(part);
    normals = meshNormals(part);
    MMI_COPY_VEC_A3(transform[0], model[0]);
    MMI_COPY_VEC_A3(transform[1], model[1]);
    MMI_COPY_VEC_A3(transform[2], row2);
    transform[3][0] = 0.0f;
    transform[3][1] = 0.0f;
    transform[3][2] = 0.0f;
    transform[3][3] = 1.0f;
    OVL_PROJECT_ORIGIN(transform, origin);
    multiply_matrix(transform, transform, *entry->matrix);
    OVL_LOAD_ROWS4(5, 6, 7, 8, transform);
    v[0] = 128.0f;
    v[1] = 128.0f;
    v[2] = 128.0f;
    v[3] = shade;
    multiply_matrix(transform, envMatrix, *entry->matrix);
    multiply_matrix(transform, camera, transform);
    OVL_LOAD_ROWS3_AND(9, 10, 11, transform, 19, v);
    multiply_matrix(transform, normalMatrix, *entry->matrix);
    multiply_matrix(transform, camera, transform);
    multiply_matrix(transform, screen, transform);
    OVL_LOAD_ROWS4(1, 2, 3, 4, transform);
    v[0] = 0.5f;
    v[1] = 0.5f;
    v[2] = 0.0f;
    v[3] = 0.0f;
    /* The fourth texture row repeats the third, as in retail. */
    OVL_LOAD_ROWS_0122(12, 13, 14, 15, texture);
    VU0_LQC2(26, 0, v);
    projected = Sg_PacketGetPtr();
    vu0_project_points(vertices, projected, part->points);
    for (facesLeft = part->faces; facesLeft > 0; facesLeft -= group->count, group = (Group *)tri) {
        tri = (Triangle *)(group + 1);
        if (group->kind == 16) {
            for (j = 0; j < group->count; j++, tri++) {
                ovl_triangle_normal(normal, projected[tri->vertex[0]], projected[tri->vertex[1]], projected[tri->vertex[2]]);
                if (normal[2] > 0.0f) {
                    continue;
                }
                {
                    u32 clipped;

                    OVL_OFF_SCREEN_BLOCK(clipped);
                    if (clipped != 0) {
                        continue;
                    }
                }
                p += 2;
                WRITE_VERTEX(22, 0);
                WRITE_VERTEX(23, 1);
                WRITE_VERTEX(24, 2);
                p += 10;
                if (++used >= PACKET_TRIANGLES) {
                    MESH_BANK_SEND_FULL(channel, packet, p, used, side);
                }
            }
        }
        if (used != 0) {
            MESH_BANK_SEND_REST(channel, packet, p, used, side);
        }
    }
    sceGsSyncPath(0, 0);
}
