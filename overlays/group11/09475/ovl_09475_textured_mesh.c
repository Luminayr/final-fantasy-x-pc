/* Draws a model with one texture that is chosen by the normals and added to the picture. The normals are turned by
 * `texture` only: the yaw of the caster and a turn of 3.6 degrees a frame, so the sheen goes round the model and does
 * not depend on the view. See mesh_banks.h for the packets. Unlike draw_animated_uv_mesh.inc.c the texture is not
 * shifted, and the corners have XYZ2 without fog. A triangle is 10 quadwords: GIF tag and three corners of STQ, RGBAQ,
 * XYZ2. */
#include "vu0.h"
#include "vu0_overlay.h"
#include "vector_ops.h"

typedef float Vec[4];
typedef Vec Matrix[4];

#include "../../textured_mesh_geometry.h"
#include "p8_api.h"

extern void vu0_project_points(Vec *, Vec *, int);

#include "../../textured_mesh_matrix.h"

#include "ffx/gs_prim.h"
#include "gs_packet.h"
#include "mesh_banks.h"

#define PACKET_TRIANGLES 20
#define TRIANGLE_QWC 10
#define SETUP_QWC 0

/* One corner: the STQ by its normal, turned by `texture`, and, two quadwords on, the XYZ. */
#define WRITE_VERTEX(vf, k) \
    OVL_PUT_STQ_NORMAL(vf, p, normals[tri->normal[k]]); \
    p++; \
    p++; /* the prefilled colour stays */ \
    OVL_PUT_XYZ(vf, p); \
    p++

void kozuka_draw_env_mesh(struct Chr *unused, MdcHdr *mesh, Matrix model, Matrix texture, u64 tex0, int alpha)
{
    Matrix screen, camera, transform;
    Vec bias, scale;
    u32 color[4];
    Vec normal;
    u32 clipped;
    MdcModelEntry *entries = mesh->entries;
    MdcModelEntry *entry;
    DmaChannel *channel;
    Qword *p;
    Qword *packet;
    int bank = 0;
    int i, j, k, side, used, facesLeft, next;
    Submesh *part;
    Group *group;
    Triangle *tri;
    Vec *vertices, *normals, *projected;

    channel = sceDmaGetChan(2);

    /* Upload the blend and texture registers. */
    GS_PACKET_BEGIN(p, 2);
    GS_PACKET_ADD(p, SCE_GS_SET_ALPHA(0, 2, 0, 1, 128), GS_REG_ALPHA_1); /* the texture added to the picture */
    GS_PACKET_ADD(p, tex0, GS_REG_TEX0_1);
    GS_PACKET_SEND(channel);

    color[0] = 128;
    color[1] = 128;
    color[2] = 128;
    color[3] = (int)(alpha << 7) / (int)color[2];

    /* Prefill both scratchpad banks with PACKET_TRIANGLES triangle packets (GIF tag and RGBAQ). */
    for (; bank < 2; bank = next) {
        next = bank + 1;
        p = TRIANGLE_BANK(bank & 1);
        MESH_BANK_BEGIN(p);
        for (k = PACKET_TRIANGLES - 1; k >= 0; k--) {
            p->q = 0;
            p->d[0] = SCE_GIF_SET_TAG(3, 1, 1, SCE_GS_SET_PRIM(GS_PRIM_TRIANGLE, 1, 1, 0, 1, 0, 0, 0, 0), 0, 3);
            p->d[1] = GIF_REGS3(GIF_REG_ST, GIF_REG_RGBAQ, GIF_REG_XYZ2);
            copy_vec(&p[2], color);
            copy_vec(&p[5], color);
            copy_vec(&p[8], color);
            p += TRIANGLE_QWC;
        }
    }

    effect_copy_screen_camera_mtx(screen, camera);
    side = 0;
    bias[0] = 1.0f;
    bias[1] = 1.0f;
    bias[2] = 1.0f;
    bias[3] = 0.0f;
    scale[0] = 0.5f;
    scale[1] = 0.5f;
    scale[2] = 0.0f;
    scale[3] = 0.0f;
    used = 0;
    VU0_SET_I_255();
    OVL_ZERO_VF21();
    VU0_LQC2(25, 0, bias);
    VU0_LQC2(12, 0, scale);
    VU0_SET_GUARD_BAND(20);
    OVL_LOAD_ROWS4(5, 6, 7, 8, texture);

    packet = GS_PACKET;
    p = packet;
    p++;
    /* every part of the model, every group of its triangles */
    for (i = 0, entry = entries; i < mesh->count; entry++, i++) {
        part = meshPart(entry);
        group = meshGroups(part);
        vertices = meshVertices(part);
        normals = meshNormals(part);
        multiply_matrix(transform, model, entry->mat);
        multiply_matrix(transform, camera, transform);
        multiply_matrix(transform, screen, transform);
        VU0_LOAD_MATRIX_ROWS(transform);
        projected = Sg_PacketGetPtr();
        vu0_project_points(vertices, projected, part->points);
        for (facesLeft = part->faces; facesLeft > 0; facesLeft -= group->count, group = (Group *)tri) {
            tri = (Triangle *)(group + 1);
            if (group->kind == 16) {
                for (j = 0; j < group->count; j++, tri++) {
                    ovl_triangle_normal(normal, projected[tri->vertex[0]], projected[tri->vertex[1]],
                                        projected[tri->vertex[2]]);
                    if (normal[2] > 0.0f) {
                        continue;
                    }
                    OVL_OFF_SCREEN(clipped);
                    if (clipped != 0) {
                        continue;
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
