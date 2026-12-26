/* Draws a mesh with its texture, the colours of its corners and fog; the side that shows its back is drawn too, dark
 * (32, 32, 32) and a little further away. The light is in the colours of the mesh already: they come from
 * mesh_light_project_bounds (light_model.inc.c) when the target is cut. Triangles outside of the picture are left
 * out.
 * Scratchpad: first the settings of a group (GIF tag, TEX0, ALPHA), for which SETUP_QWC quadwords are kept; behind
 * them two banks of 20 triangles that take turns as in mesh_banks.h. A triangle is 10 quadwords: GIF tag and three
 * corners of STQ, RGBAQ, XYZF. */
#include "ffx/gs_prim.h"
#include "gs_packet.h"
#include "omd_triangle.h"
#include "vu0.h"
#include "vu0_overlay.h"

typedef float Vec[4];
typedef Vec Matrix[4];
typedef struct {
    u8 unused; s8 type; s16 count;
    u32 pad04, texture[2]; u8 alpha[2], pad12[14];
} Packet;

extern void effect_copy_screen_camera_mtx(Matrix *, Matrix *);
extern void effect_get_fog_params(float *, void *);

#define PACKET_TRIANGLES 20
#define TRIANGLE_QWC 10
/* The packet with the settings; the triangles are in the two banks behind it. */
#define SETUP_QWC 16
#define TRIANGLE_BANK(bank) SCRATCHPAD_BANK_AT(bank, SETUP_QWC)

/* One corner: STQ, the colour of the mesh (its alpha is there already) and XYZF with the fog. */
#define PROJECT_VERTEX(reg, index) { \
    stq[0] = tri->uv[index][0] * uv_scale; \
    stq[1] = tri->uv[index][1] * uv_scale; \
    OVL_PROJECT_CORNER(reg, &vertices[tri->vertex[index]], stq, out); \
    out++; \
    out[0].w[0] = tri->color[index][0]; \
    out[0].w[1] = tri->color[index][1]; \
    out[0].w[2] = tri->color[index][2]; \
    out += 2; \
}

void mesh_draw_lit(MeshHeader *mesh, Matrix *world, Vec *vertices, int alpha)
{
    Matrix projection, view, transform;
    Vec stq __attribute__((aligned(16))), fog_params;
    int fog_color[4];
    Qword back_color;
    Qword *bank, *out;
    Vec normal __attribute__((aligned(16)));
    DmaChannel *channel;
    int remaining;
    float *normal_ptr;
    u32 full_tag;
    Qword *base_bank;
    Packet *packet;
    float uv_scale;
    int side, i, count;
    Qword *setup;

    setup = GS_PACKET;
    sceGsSyncPath(0, 0);
    setup->q = 0;
    setup->w[0] = DMA_TAG_END(3);
    setup++;
    setup->q = 0;
    setup->d[0] = SCE_GIF_SET_TAG(2, 1, 0, 0, 0, 1);
    setup->d[1] = GIF_REG_AD;
    for (i = 0; i < 2; i++) {
        int slots;
        setup = TRIANGLE_BANK(i & 1);
        setup++;
        for (slots = 0; slots < PACKET_TRIANGLES; slots++) {
            setup->q = 0;
            setup->d[0] = SCE_GIF_SET_TAG(1, 1, 1, SCE_GS_SET_PRIM(GS_PRIM_TRIANGLE, 1, 1, 1, 1, 0, 0, 0, 0), 0, 9);
            setup->d[1] = GIF_REGS_TRIANGLE(GIF_REG_ST, GIF_REG_RGBAQ, GIF_REG_XYZF2);
            setup += 2;
            setup->w[3] = alpha;
            setup += 3;
            setup->w[3] = alpha;
            setup += 3;
            setup->w[3] = alpha;
            setup += 2;
        }
    }
    back_color.w[0] = 32;
    back_color.w[1] = 32;
    back_color.w[2] = 32;
    back_color.w[3] = alpha;
    uv_scale = 1.0f / 4096.0f;
    channel = sceDmaGetChan(2);
    effect_copy_screen_camera_mtx(&projection, &view);
    effect_get_fog_params(fog_params, fog_color);
    packet = (Packet *)((u8 *)mesh + mesh->primOffset);
    sceVu0MulMatrix(&transform, &view, world);
    sceVu0MulMatrix(&transform, &projection, &transform);
    stq[2] = 1.0f;
    stq[3] = 0.0f;
    OVL_LIT_MESH_SETUP(fog_params, &transform);

    out = TRIANGLE_BANK(0);
    out->q = 0;
    out->w[0] = DMA_TAG_END(PACKET_TRIANGLES * TRIANGLE_QWC);
    bank = TRIANGLE_BANK(0);
    out = TRIANGLE_BANK(0) + 1;
    side = 0;
    count = 0;
    remaining = mesh->primCount;
    if (remaining > 0) {
        /* DEBT(FAKE): the two variables only hold a constant; with the constants written below 3 instructions are
         * off */
        base_bank = TRIANGLE_BANK(0);
        full_tag = DMA_TAG_END(PACKET_TRIANGLES * TRIANGLE_QWC);
        normal_ptr = normal; /* DEBT(FAKE): only the address of normal; with normal itself 36 instructions are off */
        do {
            ColorTriangle *tri = (ColorTriangle *)(packet + 1);
            Qword *addr;
            addr = GS_PACKET + 2;
            GS_PACKET_ADD(addr, ((u64)packet->texture[1] << 32) | packet->texture[0], GS_REG_TEX0_1);
            GS_PACKET_ADD(addr, ((u64)packet->alpha[1] << 32) | packet->alpha[0], GS_REG_ALPHA_1);
            sceGsSyncPath(0, 0);
            sceDmaSend(channel, GS_PACKET_DMA);
            if (packet->type == 16) {
                for (i = 0; i < packet->count; i++, tri++) {
                    u64 clipped;
                    out++;
                    PROJECT_VERTEX(22, 0);
                    PROJECT_VERTEX(23, 1);
                    PROJECT_VERTEX(24, 2);
                    OVL_OFF_SCREEN_BLOCK(clipped);
                    if (clipped) {
                        out -= TRIANGLE_QWC;
                    } else {
                        OVL_FACE_NORMAL_LOADED(normal_ptr);
                        if (normal[2] > 0.0f) {
                            Qword *p;
                            p = out - 8;
                            MMI_COPY_VEC_A3(p, &back_color);
                            p = out - 7;
                            p->w[2] -= 4096;
                            p = out - 5;
                            MMI_COPY_VEC_A3(p, &back_color);
                            p = out - 4;
                            p->w[2] -= 4096;
                            p = out - 2;
                            MMI_COPY_VEC_A3(p, &back_color);
                            p = out - 1;
                            p->w[2] -= 4096;
                        }
                        if (++count >= PACKET_TRIANGLES) {
                            sceGsSyncPath(0, 0);
                            side ^= 1;
                            sceDmaSend(channel, DMA_SCRATCHPAD_CHAIN(bank));
                            out = !side ? base_bank : TRIANGLE_BANK(1);
                            out->q = 0;
                            bank = out;
                            out->w[0] = full_tag;
                            out++;
                            count = 0;
                        }
                    }
                }
            }
            if (count) {
                bank->q = 0;
                bank->w[0] = DMA_TAG_END(count * TRIANGLE_QWC);
                side ^= 1;
                out = !side ? base_bank : TRIANGLE_BANK(1);
                sceGsSyncPath(0, 0);
                sceDmaSend(channel, DMA_SCRATCHPAD_CHAIN(bank));
                out->q = 0;
                bank = out;
                out->w[0] = full_tag;
                out++;
                count = 0;
            }
            remaining -= packet->count;
            packet = (Packet *)tri;
        } while (remaining > 0);
    }
    sceGsSyncPath(0, 0);
}
