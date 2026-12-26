/* Overlay 09490: Power Shot, moves and draws all particles of a manager for one frame. While the game stands still
 * they are drawn, but do not go on. Returns 1 when none is left. */
#include "particle_step.h"
#include "p8_effects.h"
#include "vu0.h"

#include "ovl_resident.h"
#include "vector_ops.h"
#include "p8_api.h"
extern P8PppMgr *g_PppCurrentHeapMgr;
extern float g_pppWorldMatrix[4][4];
extern float g_pppCameraMatrix[4][4];
extern float g_pppWorldViewMatrix[4][4];
extern float g_pppScreenMatrix[4][4];
extern float g_pppWorldScreenMatrix[4][4];
extern float g_pppChrScale[4];
extern s32 g_pppUpdatePaused;
extern u8 *g_pppPacketPtr;

extern void sceVu0CopyVectorXYZ(float *, float *);
extern s32 effect_sound_seq_update_gated(P8SoundSequence *);
extern int effect_list_remove(P8List *, P8PObj *);
extern void effect_list_iter_next(P8List *);
extern P8PObj *effect_list_iter_get(P8List *);

/* The links of a list seen as a node: prev is the head, val the cursor. */
static inline void effect_list_iter_begin(P8Node *ends)
{
    ends->val = ends->prev;
}

s32 particle_mgr_update_gated(P8PppMgr *manager, u8 *packet) {
    float world[4][4];
    float identity[4][4];
    float offset[4];
    s32 live;
    P8PObj *particle;
    P8List *list;

    list = &manager->list;
    effect_list_iter_begin(&list->links.node);
    g_pppUpdatePaused = 1;
    live = 0;
    if (Sg_GetCurExecFrames() != 0) {
        g_pppUpdatePaused = 0;
    }
    g_PppCurrentHeapMgr = manager;
    if (packet != 0) {
        g_pppPacketPtr = packet;
    }

    effect_copy_screen_camera_mtx(&g_pppScreenMatrix[0][0], &g_pppCameraMatrix[0][0]);
    sceVu0UnitMatrix(&identity[0][0]);

    while ((particle = effect_list_iter_get(list)) != 0) {
        /* Flags: 0x8000 live, 1 paused, 0x4000 to be removed. Paused and delayed particles count as live. */
        if (particle->flags & 0x8000) {
            if (!(particle->flags & 1)) {
                if (particle->delay == 0) {
                    Slot80 *slot = (Slot80 *)particle;
                    s32 finished;

                    if (Sg_GetCurExecFrames() != 0) {
                        /* on_tick in every frame, on_frame once at frame `trigger` */
                        if (particle->on_tick != 0) {
                            particle->on_tick(particle);
                        }
                        if (particle->on_frame != 0 && particle->trigger == particle->frame) {
                            particle->on_frame(particle);
                        }
                    }

                    /* the axes: from the angles in one step, given as a matrix, or from the angles one after the
                     * other */
                    switch (particle->mode) {
                    case 1:
                        sceVu0RotMatrix(&world[0][0], &identity[0][0], particle->rot.f);
                        break;
                    case 2:
                        copy_vec(world[0], particle->basis.matrix[0]);
                        copy_vec(world[1], particle->basis.matrix[1]);
                        copy_vec(world[2], particle->basis.matrix[2]);
                        copy_vec(world[3], identity[3]);
                        break;
                    default:
                        sceVu0RotMatrixZ(&world[0][0], &identity[0][0], particle->rot.f[2]);
                        sceVu0RotMatrixX(&world[0][0], &world[0][0], particle->rot.f[0]);
                        sceVu0RotMatrixY(&world[0][0], &world[0][0], particle->rot.f[1]);
                        break;
                    }

                    /* the offset turns with the particle, but does not grow with it */
                    sceVu0ApplyMatrix(offset, &world[0][0], particle->offset.f);
                    sceVu0ScaleVectorXYZ(world[0], world[0], particle->scale.f[0]);
                    sceVu0ScaleVectorXYZ(world[1], world[1], particle->scale.f[1]);
                    sceVu0ScaleVectorXYZ(world[2], world[2], particle->scale.f[2]);
                    world[3][0] = particle->trans.f[0] + offset[0];
                    world[3][1] = particle->trans.f[1] + offset[1];
                    world[3][2] = particle->trans.f[2] + offset[2];
                    sceVu0CopyVectorXYZ(particle->position.f, world[3]);
                    sceVu0CopyMatrix(&g_pppWorldMatrix[0][0], &world[0][0]);
                    if (particle->slotCallbacks != 0) {
                        g_pppSlotCallbackTable = particle->slotCallbacks;
                    }
                    MMI_COPY_VEC_A3(g_pppChrScale, particle->color.f);
                    sceVu0MulMatrix(&g_pppWorldViewMatrix[0][0], &g_pppCameraMatrix[0][0], &g_pppWorldMatrix[0][0]);
                    sceVu0MulMatrix(&g_pppWorldScreenMatrix[0][0], &g_pppScreenMatrix[0][0], &g_pppWorldViewMatrix[0][0]);

                    if (!(particle->flags & 0x4000)) {
                        g_PppCurrentHeapMgr = manager;
                        finished = _pppRunPart(slot, PARTICLE_STEP_CALLBACKS);
                    } else {
                        particle->flags &= ~0x4000;
                        finished = 1;
                    }

                    if (finished == 1) {
                        g_PppCurrentHeapMgr = manager;
                        _pppAllFreePObject(slot);
                        particle->flags &= ~0x8000;
                        effect_list_remove(list, particle);
                    } else if (particle->partCallbacks != 0) {
                        pppCallObjectCallbacks(slot, particle->partCallbacks, particle);
                    }

                    if (Sg_GetCurExecFrames() != 0) {
                        if (particle->attachment != 0) {
                            effect_vec_copy(particle->attachment, world[3]);
                            effect_sound_seq_update_gated(particle->attachment);
                        }
                        particle->frame++;
                    }
                } else {
                    if (Sg_GetCurExecFrames() != 0) {
                        particle->delay--;
                    }
                }
            }
            live++;
        }

        /* if it was removed, the list already stands at the next one */
        if (particle == effect_list_iter_get(list)) {
            effect_list_iter_next(list);
        }
    }

    return live == 0;
}
