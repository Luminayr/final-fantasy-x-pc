/* Draws a round spot at every point of two lists (a trail of drops): a triangle fan around the point, reddish and
 * opaque in the middle, with alpha 0 at the edge. On it the picture of the other frame buffer is seen shifted by
 * FAN_OFFSET_Y, as through a lens (what it stands for is a guess). Method of a node: it visits the children first and
 * draws only on the first visit with this mark.
 * Packet of a spot at g_ego_packet_ptr, in quadwords: 0 the tag of the ordering table, 1 the GIF tag of the
 * settings, 2 to 6 TEX0, TEST, ALPHA, CLAMP and TEX1, 7 the GIF tag of the fan, then RGBAQ, STQ and XYZF of the
 * centre and of nine corners around it, the last the same as the first. The includer defines FAN_OFFSET_Y. */
#include "ffx/int64.h"
#include "ffx/gs_regs.h"
#include "ffx/gs_prim.h"
#include "ffx/gs_values.h"

#include "p6_overlay.h"
#include "vu0.h"
#include "vu0_overlay.h"

extern unsigned char *g_ego_packet_ptr;
extern float g_ego_camera_mtx[][4], g_ego_screen_mtx[][4], FAN_OFFSET_Y;
extern void *Sg_GetDBuffDC(int *);
extern void op_packet_add_ot_model(void *, int, int, int);

typedef struct {
    u64 frame;
    u8 pad08[0x170 - 8];
} DrawEnvironment;

typedef struct {
    u8 pad00[0x60];
    DrawEnvironment draw[2];
} DoubleBuffer;

typedef union {
    u_long128 ul128;
    u64 ul64[2];
    unsigned int ui32[4];
} FanQw;

typedef struct {
    u8 pad[36];
    EgoFloat4 *points[2];
    u16 count[2];
} PointLists;
typedef struct {
    EgoNode node;
    PointLists *lists;
    u16 radius;
} FanNode;
typedef struct {
    EgoFloat4 position, color;
    u8 pad20[8];
    float (*projection)[4];
    int depth;
    EgoFloat4 offset;
    u64 texture;
    float dimensions[2];
    float center[4];
    float (*view)[4];
    u8 *packet;
    u8 clipped;
} FanParams;

enum {
    FAN_QW = 7,                       /* where the fan starts in the packet */
    FAN_CORNERS = 10,                 /* with the centre */
    FAN_END_QW = FAN_QW + 1 + FAN_CORNERS * 3,
    /* Depth of one bucket of the ordering table for a z in 28.4. OVL_PUT_FAN stores z as a float, though, so
     * the quotient is above the last bucket for every positive z, and all spots come into that one. */
    FAN_BUCKET_DEPTH = 0x3000
};

void EgoDttTail_visit(EgoIter *it)
{
    float local[4][4] __attribute__((aligned(16)));
    float projection[4][4] __attribute__((aligned(16)));
    FanParams p;
    int depth[4] __attribute__((aligned(16)));
    EgoNode *parent = it->cur, *child;
    FanNode *node;
    int group, i, db;
    DoubleBuffer *env;
    unsigned long long frame; /* as u64 the original code does not come out; only bits 0 to 29 are used, so 32 bits are enough */
    if (parent->mark == it->mark) {
        it->done = 0;
    } else {
        for (child = parent->last; child != parent;) {
            it->cur = child;
            child = child->prev;
            it->cur->klass->methods[EGO_NODE_VISIT].visit(it);
        }
        it->cur = parent;
        parent->mark = it->mark;
        it->done = 1;
    }
    if (!(it->done & 1)) return;

    /* what all spots have in common */
    node = (FanNode *)it->cur;
    local[0][1] = 0.0f;
    local[0][2] = 0.0f;
    local[0][3] = 0.0f;
    local[1][0] = 0.0f;
    local[1][2] = 0.0f;
    local[1][3] = 0.0f;
    local[2][0] = 0.0f;
    local[2][1] = 0.0f;
    local[2][3] = 0.0f;
    p.color.x = 160.0f;
    p.color.z = p.color.y = 126.0f;
    p.color.w = 128.0f;
    p.view = p.projection = g_ego_screen_mtx;
    p.center[2] = p.center[3] = (float)node->radius;
    p.center[0] = 1791.5f;
    p.center[1] = 1839.5f;
    p.dimensions[0] = 512.0f;
    p.dimensions[1] = 256.0f;
    env = Sg_GetDBuffDC(&db);
    p.offset.x = 0;
    p.offset.y = FAN_OFFSET_Y;
    p.offset.z = 0;
    /* the frame buffer that is not drawn to, as a texture of 512 x 256 */
    frame = (env->draw + (((u32)db + 1) & 1))->frame;
    p.texture = ((frame & 511) << 5) | (((frame >> 16) & 63) << 14) | (((frame >> 24) & 63) << 20) |
        ((u64)9 << 26) | ((u64)8 << 30);
    p.clipped = 0;
    for (group = 0; group < 2; group++) {
        EgoFloat4 *point = node->lists->points[group];
        for (i = 0; i < node->lists->count[group]; i++, point++) {
            u8 *base, *fan;
            int flags;
            int z;

            /* the corners, projected by VU0 */
            sceVu0ApplyMatrix(local[3], g_ego_camera_mtx, point);
            sceVu0CopyVector(&p.position, local[3]);
            local[0][0] = local[1][1] = local[2][2] = 1.0f;
            sceVu0MulMatrix(projection, g_ego_screen_mtx, local);
            base = g_ego_packet_ptr;
            OVL_FAN_SETUP(p.view, p.projection, &p);
            fan = base + FAN_QW * 16;
            p.packet = fan;
            OVL_FAN_PROJECT(&p);
            /* DEBT(FAKE): uses that only keep these values in saved registers; without all five 42 instructions
             * off, without one 6 to 42 */
            OVL_GET_STATUS(flags);
            flags &= 0x80;
            if (flags == 0) {
                OVL_PUT_FAN(&p, fan, depth);
                OVL_CLEAR(flags);
            }
            OVL_AND(flags, 0x80);
            if (!flags) {
                z = depth[2];
                ((FanQw *)base)[FAN_QW].ul64[0] =
                    SCE_GIF_SET_TAG(FAN_CORNERS, 1, 1, SCE_GS_SET_PRIM(GS_PRIM_TRIANGLE_FAN, 1, 1, 0, 1, 0, 0, 0, 0),
                                    0, 3);
                p.packet = base + FAN_END_QW * 16;
                ((FanQw *)fan)->ul64[1] = GIF_REGS3(GIF_REG_RGBAQ, GIF_REG_ST, GIF_REG_XYZF2);
                p.depth = z;
                flags = 1;
            } else {
                flags = 0;
            }
            if (flags) {
                u64 *start = (u64 *)g_ego_packet_ptr;
                u64 *tag;
                u8 *end = p.packet;

                /* the settings, then link the packet */
                start[2] = SCE_GIF_SET_TAG(5, 1, 0, 0, 0, 1);
                tag = start + 2;
                g_ego_packet_ptr = end;
                p.packet = (u8 *)tag;
                tag[1] = GIF_REG_AD;
                tag[2] = p.texture;
                tag[3] = GS_REG_TEX0_1;
                /* the alpha test always fails: only the picture is written, not Z */
                tag[4] = SCE_GS_SET_TEST(1, 0, 0, 1, 0, 0, 1, 3);
                tag[5] = GS_REG_TEST_1;
                tag[6] = SCE_GS_SET_ALPHA(0, 1, 0, 1, 0);
                tag[7] = GS_REG_ALPHA_1;
                tag[8] = SCE_GS_SET_CLAMP(2, 2, 1, 511, 1, 415);
                tag[9] = GS_REG_CLAMP_1;
                tag[10] = SCE_GS_SET_TEX1(1, 0, 1, 1, 0, 0, 0);
                tag[11] = GS_REG_TEX1_1;
                op_packet_add_ot_model(start, (u32)(end - (u8 *)start) >> 4, p.depth / FAN_BUCKET_DEPTH, 0);
            }
        }
    }
}
