/* Draws a model in one colour with one texture that is chosen by the normals and shifted by (u, v). The normals
 * are turned by `texture` only: it is a unit matrix in 09310, 09392, 09394 and 09716 and a quarter turn in 09397,
 * so the texture goes with the model, not with the view. MATERIAL_BLEND adds it to the picture (0x48: 09310,
 * 09716) or takes it off the picture (0x42: 09392, 09394, 09397). There is no light and no fog, and the model's
 * own texture is not used. Triangles that show their back or lie outside of the picture are left out. See
 * mesh_banks.h for the packets.
 * ALPHA and TEX0 are sent once before the banks are filled. A triangle is 10 quadwords: GIF tag and three corners
 * of STQ, RGBAQ, XYZF; the tag and the colour are written once before the loop.
 * The includer defines PROJECT_VERTICES, the function that projects the corners, MATERIAL_BLEND, MATERIAL_RED,
 * MATERIAL_GREEN and MATERIAL_UV_SCALE; if wanted MATERIAL_POSITION_SCALE (the position moves the texture too),
 * MATERIAL_UV_ALPHA_ARGS (the order of the last three parameters) and DRAW_FIRST_ENTRY_ONLY (only the first part). */
#include "vu0.h"
#include "vu0_overlay.h"
#include "ffx/gs_prim.h"
#include "gs_packet.h"
#include "mesh_banks.h"

typedef float Vec[4];
typedef Vec Matrix[4];

#include "textured_mesh_geometry.h"

extern void effect_copy_screen_camera_mtx(Matrix, Matrix);
extern void PROJECT_VERTICES(Vec *, Vec *, int);

#include "textured_mesh_matrix.h"

#define PACKET_TRIANGLES 20
#define TRIANGLE_QWC 10
#define SETUP_QWC 0

/* The STQ of one corner by its normal (and its scaled position), both turned by `texture`. */
#ifdef MATERIAL_POSITION_SCALE
#define CORNER_STQ(vf, k) OVL_PUT_STQ_SCROLL_POSITION(vf, p, normals[tri->normal[k]], vertices[tri->vertex[k]])
#else
#define CORNER_STQ(vf, k) OVL_PUT_STQ_SCROLL(vf, p, normals[tri->normal[k]])
#endif
/* The XYZF of one corner two quadwords after its STQ, with z raised by 100: nearer than the
 * model that is there already. */
#define CORNER_XYZ(vf) \
    p++; \
    p++; \
    OVL_PUT_XYZF_RAISED(vf, p); \
    p++
#define WRITE_VERTEX(vf, k) CORNER_STQ(vf, k); CORNER_XYZ(vf)

static inline void copy_qword(void *dst, void *src)
{
    MMI_COPY_VEC_A3(dst, src);
}

#ifndef MATERIAL_UV_ALPHA_ARGS
#define MATERIAL_UV_ALPHA_ARGS float u, int alpha, float v
#endif
void mesh_draw_animated_uv(void *unused, MdcHdr *mesh, Matrix model, Matrix texture, u64 tex0, MATERIAL_UV_ALPHA_ARGS)
{
    Matrix screen, camera, transform;
    Vec bias, scale;
#ifdef MATERIAL_POSITION_SCALE
    Vec positionScale;
#endif
    u32 color[4];
    Vec normal;
#ifndef DRAW_FIRST_ENTRY_ONLY
    MdcModelEntry *entries = mesh->entries;
#endif
    MdcModelEntry *entry;
    DmaChannel *channel;
    Qword *p;
    Qword *packet;
#ifdef DRAW_FIRST_ENTRY_ONLY
    /* The first-entry variant fills the banks with j, and declares the entry table and i late, which orders their
     * spill slots as in retail. */
    int j, k, side, used, facesLeft;
    MdcModelEntry *entries;
    int i;
#else
    int i, j, k, side, used, facesLeft;
#endif
    Submesh *part;
    Group *group;
    Triangle *tri;
    Vec *vertices, *normals, *projected;
#ifdef MATERIAL_POSITION_SCALE
#define CAMERA camera
#else
    /* Without the position scale the camera matrix goes through a pointer spilled after the loop copies. */
    Vec *cam;
#define CAMERA cam
#endif

    sceGsSyncPath(0, 0);
    channel = sceDmaGetChan(2);

    /* Upload the blend and texture registers. */
    GS_PACKET_BEGIN(p, 2);
    GS_PACKET_ADD(p, MATERIAL_BLEND, GS_REG_ALPHA_1);
    GS_PACKET_ADD(p, tex0, GS_REG_TEX0_1);
    GS_PACKET_SEND(channel);
#ifndef MATERIAL_POSITION_SCALE
    cam = camera;
#endif
    color[0] = MATERIAL_RED;
    color[1] = MATERIAL_GREEN;
    color[2] = 128;
    color[3] = (int)(alpha << 7) / (int)color[2];

    /* Prefill both scratchpad banks with 20 triangle packets (GIF tag and RGBAQ). */
    for (j = 0; j < 2; j++) {
        p = TRIANGLE_BANK(j & 1);
        MESH_BANK_BEGIN(p);
        for (k = PACKET_TRIANGLES - 1; k >= 0; k--) {
            p->q = 0;
            p->d[0] = SCE_GIF_SET_TAG(3, 1, 1, SCE_GS_SET_PRIM(GS_PRIM_TRIANGLE, 1, 1, 0, 1, 0, 0, 0, 0), 0, 3);
            p->d[1] = GIF_REGS3(GIF_REG_ST, GIF_REG_RGBAQ, GIF_REG_XYZF2);
            copy_qword(&p[2], color);
            copy_qword(&p[5], color);
            copy_qword(&p[8], color);
            p++; /* the tag */
            p += 3; /* one corner: STQ, colour, XYZF */
            p += 3;
            p += 3;
        }
    }

    /* the constants of the VU0 blocks: $vf5-$vf8 normal to texture, $vf25 and $vf19 what is added to it and its scale,
     * $vf16 the scale of the position, $vf17 the shift and in z what is added to the depth, $vf20 and $vf21 the
     * limits of the picture */
    effect_copy_screen_camera_mtx(screen, CAMERA);
    side = 0;
    bias[0] = 1.0f;
    bias[1] = 1.0f;
    bias[2] = 1.0f;
    bias[3] = 0.0f;
    scale[0] = MATERIAL_UV_SCALE;
    scale[1] = MATERIAL_UV_SCALE;
    scale[2] = 0.0f;
    scale[3] = 0.0f;
#ifdef MATERIAL_POSITION_SCALE
    positionScale[0] = MATERIAL_POSITION_SCALE;
    positionScale[1] = MATERIAL_POSITION_SCALE;
    positionScale[2] = 0.0f;
    positionScale[3] = 0.0f;
#endif
    used = 0;
    VU0_SET_I_255();
    OVL_ZERO_VF21();
    VU0_LQC2(25, 0, bias);
#ifdef MATERIAL_POSITION_SCALE
    OVL_LOAD_2(19, scale, 16, positionScale);
#else
    VU0_LQC2(19, 0, scale);
#endif
    VU0_SET_GUARD_BAND(20);
    OVL_LOAD_ROWS4(5, 6, 7, 8, texture);
    bias[0] = u;
    bias[1] = v;
    bias[2] = 100.0f;
    bias[3] = 0.0f;
    VU0_LQC2(17, 0, bias);

    packet = GS_PACKET;
    p = GS_PACKET + 1;
#ifdef DRAW_FIRST_ENTRY_ONLY
    entries = mesh->entries;
    for (i = 0, entry = entries; i < 1; entry++, i++) {
#else
    for (i = 0, entry = entries; i < mesh->count; entry++, i++) {
#endif
        part = meshPart(entry);
        group = meshGroups(part);
        vertices = meshVertices(part);
        normals = meshNormals(part);
        multiply_matrix(transform, model, entry->mat);
        multiply_matrix(transform, CAMERA, transform);
        multiply_matrix(transform, screen, transform);
        VU0_LOAD_MATRIX_ROWS(transform);
#ifdef DRAW_FIRST_ENTRY_ONLY
        do {
            projected = Sg_PacketGetPtr();
            PROJECT_VERTICES(vertices, projected, part->points);
        } while (0);
#else
        projected = Sg_PacketGetPtr();
        PROJECT_VERTICES(vertices, projected, part->points);
#endif
        for (facesLeft = part->faces; facesLeft > 0; facesLeft -= group->count, group = (Group *)tri) {
            tri = (Triangle *)(group + 1);
            if (group->kind == 16) {
                for (j = 0; j < group->count; j++, tri++) {
                    ovl_triangle_normal(normal, projected[tri->vertex[0]], projected[tri->vertex[1]],
                                        projected[tri->vertex[2]]);
                    if (normal[2] > 0.0f) {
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
