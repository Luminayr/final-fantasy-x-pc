/* Draws a model with its own texture, lit, and in the same packet a second time with a texture that is chosen by the
 * normals and added to the picture. The normals are turned by `texture` only; both users (09206, 09630) turn it by
 * 3.6 degrees a frame, so the sheen goes round the model and does not depend on the view. Triangles outside of the
 * picture are left out, and those that show one side: winding says which. See mesh_banks.h for the packets.
 * A triangle is 23 quadwords: GIF tag, ALPHA, TEX0, three corners of STQ, RGBAQ, XYZF; then ALPHA, TEX0 and the
 * corners again. The settings and the colour of the second pass are written once before the loop, so a triangle only
 * fills in the first TEX0 and the corners. */
#include "vu0.h"
#include "vu0_overlay.h"
#include "color_modulate.h"
#include "ffx/oef2.h"
#include "ffx/gs_prim.h"
#include "gs_packet.h"
#include "mesh_banks.h"

typedef float Vec[4];
typedef Vec Matrix[4];

#include "textured_mesh_geometry.h"

extern struct Oef2Hdr g_effect_oef2_data;
extern void effect_copy_screen_camera_mtx(Matrix, Matrix);
extern void effect_get_light_dir_mtx(Matrix);
extern void vu0_project_points(Vec *, Vec *, int);

#include "textured_mesh_matrix.h"

#define PACKET_TRIANGLES 20
#define TRIANGLE_QWC 23
#define SETUP_QWC 0

/* One corner: STQ, RGBA and XYZF of the lit pass at p, STQ and XYZF of the pass with the texture by normal at q. */
#define WRITE_VERTEX(vf, k) \
    OVL_PUT_STQ_S16(vf, p, tri->uv[k]); \
    p++; \
    OVL_PUT_STQ_NORMAL(vf, q, normals[tri->normal[k]]); \
    q += 2; \
    OVL_PUT_LIT_COLOR(p); \
    p->w[3] = litAlpha; \
    p++; \
    OVL_PUT_XYZF_2(vf, p, q); \
    q++; \
    p++

/* Face normal of the projected triangle (corners stay in vf22..vf24); returns its z. */
static inline float face_z(Vec normal, Triangle *tri, Vec *projected)
{
    ovl_triangle_normal(normal, projected[tri->vertex[0]], projected[tri->vertex[1]],
                        projected[tri->vertex[2]]);
    return normal[2];
}

static inline void copy_qword(void *dst, void *src)
{
    MMI_COPY_VEC_A3(dst, src);
}

void mesh_draw_two_pass(void *unused, MdcHdr *mesh, Matrix model, Matrix normalMatrix, Matrix light, Matrix texture,
                        int litAlpha, int secondAlpha, int winding)
{
    Matrix screen, camera, transform, lighting;
    Vec neutral, bias, scale;
    u32 color[4];
    Vec normal;
    MdcModelEntry *entry;
    DmaChannel *channel;
    Vec *normals;
    Qword *p;
    Qword *q;
    Qword *packet;
    u64 tex;
    int i, j, k, side, used, facesLeft;
    Submesh *part;
    Group *group;
    Triangle *tri;
    Vec *vertices, *projected;

    sceGsSyncPath(0, 0);
    color[0] = 128;
    color[1] = 128;
    color[2] = 128;
    color[3] = (int)(secondAlpha << 7) / (int)color[2];
    tex = *(u64 *)op_oef2_a_get(&g_effect_oef2_data, OEF2_TABLE_TEXTURES, 14);

    /* Prefill both scratchpad banks with 20 triangle packets (GIF tag, ALPHA, TEX0 and RGBAQ). */
    for (j = 0; j < 2; j++) {
        p = TRIANGLE_BANK(j & 1);
        MESH_BANK_BEGIN(p);
        for (k = PACKET_TRIANGLES - 1; k >= 0; k--) {
            p->q = 0;
            p->d[0] = SCE_GIF_SET_TAG(2, 1, 1, SCE_GS_SET_PRIM(GS_PRIM_TRIANGLE, 1, 1, 0, 1, 0, 0, 0, 0), 0, 11);
            p->d[1] = GIF_REGS2(GIF_REG_AD, GIF_REG_TEX0_1) |
                (GIF_REGS_TRIANGLE(GIF_REG_ST, GIF_REG_RGBAQ, GIF_REG_XYZF2) << 8);
            q = p + 12;
            p++;
            p->d[0] = SCE_GS_SET_ALPHA(0, 1, 0, 1, 128);
            p->d[1] = GS_REG_ALPHA_1;
            q->d[0] = SCE_GS_SET_ALPHA(0, 2, 0, 1, 128);
            q->d[1] = GS_REG_ALPHA_1;
            q++;
            q->d[0] = tex;
            q++;
            copy_qword(&q[1], color);
            copy_qword(&q[4], color);
            copy_qword(&q[7], color);
            p = q + 9;
        }
    }

    side = 0;
    channel = sceDmaGetChan(2);
    used = 0;
    /* the constants of the VU0 blocks: $vf5-$vf8 normal to texture, $vf25 and $vf12 what is added to it and its scale,
     * $vf13-$vf16 light to colour, $vf19 the base colour, $vf20 and $vf21 the limits of the picture */
    effect_copy_screen_camera_mtx(screen, camera);
    effect_get_light_dir_mtx(lighting);
    litAlpha = modulate(128, litAlpha, 128);
    bias[0] = 1.0f;
    bias[1] = 1.0f;
    bias[2] = 1.0f;
    bias[3] = 0.0f;
    scale[0] = 0.5f;
    scale[1] = 0.5f;
    scale[2] = 0.0f;
    scale[3] = 0.0f;
    VU0_SET_I_255();
    OVL_ZERO_VF21();
    OVL_LOAD_2(25, bias, 12, scale);
    VU0_SET_GUARD_BAND(20);
    OVL_LOAD_ROWS4(5, 6, 7, 8, texture);
    OVL_LOAD_ROWS4(13, 14, 15, 16, light);
    neutral[0] = 128.0f;
    neutral[1] = 128.0f;
    neutral[2] = 128.0f;
    neutral[3] = 128.0f;
    VU0_LQC2(19, 0, neutral);

    packet = GS_PACKET;
    p = GS_PACKET + 1;
    /* every part of the model, every group of its triangles */
    for (i = 0, entry = mesh->entries; i < mesh->count; entry++, i++) {
        part = meshPart(entry);
        group = meshGroups(part);
        vertices = meshVertices(part);
        normals = meshNormals(part);
        multiply_matrix(transform, model, entry->mat);
        multiply_matrix(transform, camera, transform);
        multiply_matrix(transform, screen, transform);
        VU0_LOAD_MATRIX_ROWS(transform); /* $vf1-$vf4 */
        projected = Sg_PacketGetPtr();
        vu0_project_points(vertices, projected, part->points);
        multiply_matrix(transform, normalMatrix, entry->mat);
        multiply_matrix(transform, lighting, transform);
        OVL_LOAD_ROWS3(9, 10, 11, transform); /* normal to light */
        for (facesLeft = part->faces; facesLeft > 0; facesLeft -= group->count, group = (Group *)tri) {
            tex = ((u64)group->tex0[1] << 32) | group->tex0[0];
            tri = (Triangle *)(group + 1);
            if (group->kind == 16) {
                for (j = 0; j < group->count; j++, tri++) {
                    if (winding == 1 ? face_z(normal, tri, projected) > 0.0f
                                     : face_z(normal, tri, projected) < 0.0f) {
                        continue;
                    }
                    {
                        u32 clipped;

                        OVL_OFF_SCREEN(clipped);
                        if (clipped != 0) {
                            continue;
                        }
                    }
                    p += 2;
                    p->d[0] = tex;
                    p++;
                    q = p + 11;
                    WRITE_VERTEX(22, 0);
                    WRITE_VERTEX(23, 1);
                    WRITE_VERTEX(24, 2);
                    p = q;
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
