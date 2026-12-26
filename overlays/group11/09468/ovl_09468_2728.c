/* Overlay 09468: Sunburst and Dark Matter, one particle: fades its color, then draws it with the matrix of its node. */
#include "particle_step.h"
#include "vu0.h"
#include "ovl_09468_node.h"

#include "ovl_resident.h"
#include "p6_overlay.h"
#include "vu0_overlay.h"
extern HeapMgr *g_PppCurrentHeapMgr;
extern float g_pppWorldMatrix[4][4];
extern float g_pppWorldViewMatrix[4][4];
extern float g_pppWorldScreenMatrix[4][4];
extern float g_pppChrScale[4];
extern void *g_pppPacketPtr;
extern void *g_ego_packet_ptr;

extern void EgoWotPart_cleanup(void *);

void EgoWotPart_draw_cb(void *node, void *unused)
{
    EgoWotPart *part = node;
    float scale[4];
    int fade[4];
    Slot80 *particle = &part->particle;
    EgoWotPartRef ref;

    /* flags: 2 not drawn, 1 the color changes, 4 the particle is over */
    if (part->flags & 2) {
        return;
    }
    if (part->delay > 0) {
        if (g_pppUpdatePaused == 0) {
            part->delay--;
        }
        return;
    }
    op_zbuf_fill(0);
    if (g_pppUpdatePaused == 0) {
        u32 flags = part->flags;
        if (flags & 1) {
            int frames_left = part->remaining;
            u16 frames_left_u16 = (u16)part->remaining;
            fade[1] = part->duration;
            fade[0] = frames_left;
            OVL_FADE_FTOI12(fade, &part->startColor, &part->targetColor);
            part->particle.scale[0] = (u16)fade[0];
            part->particle.scale[1] = (u16)fade[1];
            part->particle.scale[2] = (u16)fade[2];
            part->particle.scale[3] = (u16)fade[3];
            if (frames_left == 0) {
                part->flags = flags & ~1U;
            }
            part->remaining = frames_left_u16 - 1;
        }
    }
    g_pppChrScale[0] = 1.0f;
    g_pppChrScale[1] = 1.0f;
    g_pppChrScale[2] = 1.0f;
    g_pppChrScale[3] = 1.0f;
    sceVu0CopyVector(scale, &part->scale);
    sceVu0CopyMatrix(g_pppWorldMatrix, part->transform->mA0);
    sceVu0ScaleVector(g_pppWorldMatrix[0], g_pppWorldMatrix[0], scale[0]);
    sceVu0ScaleVector(g_pppWorldMatrix[1], g_pppWorldMatrix[1], scale[1]);
    sceVu0ScaleVector(g_pppWorldMatrix[2], g_pppWorldMatrix[2], scale[2]);
    {
        EgoStdMat *transform = part->transform;
        float nodeScale = transform->scale.w;
        int bits;
        OVL_VEC3_SCALE_INPLACE_F(scale, nodeScale, bits);
        sceVu0MulVector(scale, scale, &transform->scale);
    }
    scale[3] = 1.0f;
    sceVu0CopyVector(part->particle.pose.scale, scale);
    sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppCameraMatrix, g_pppWorldMatrix);
    sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
    g_pppPacketPtr = g_ego_packet_ptr;
    g_PppCurrentHeapMgr = part->heap;
    if (_pppRunPart(particle, PARTICLE_STEP_CALLBACKS) != 0) {
        g_PppCurrentHeapMgr = part->heap;
        _pppAllFreePObject(particle);
        ref.part = part;
        EgoWotPart_cleanup(&ref);
        part->flags |= 4U;
    }
    g_ego_packet_ptr = g_pppPacketPtr;
    if (g_pppUpdatePaused == 0 && part->partCallbacks != 0) {
        pppCallObjectCallbacks(particle, part->partCallbacks, part->context);
    }
}
