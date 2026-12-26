/* Shared: one frame of the light in front of the reaper. The function that should move the light around him is empty,
 * so it keeps its place. */
#include "particle_step.h"
#include "particle_runtime.h"

#include "ovl_resident.h"
extern HeapCfg *particle_data;
extern HeapMgr g_particle_heap_mgr;
extern float g_reaper_anchor_mtx[4][4];
extern int g_hits_done;
extern float g_reaper_part3_local_pos[4];

extern float g_pppWorldMatrix[4][4];
extern float g_pppCameraMatrix[4][4];
extern float g_pppWorldViewMatrix[4][4];
extern float g_pppScreenMatrix[4][4];
extern float g_pppWorldScreenMatrix[4][4];

extern void effect_debug_pad_transform_step(float *, s32 *, float *, float, int, float); /* empty */

int reaper_light_part3_update(Slot80 *slot)
{
    float position[4];

    effect_debug_pad_transform_step(g_reaper_part3_local_pos, 0, 0, 0.1000000015f, 0, 0.0f);
    sceVu0ApplyMatrix(position, g_reaper_anchor_mtx, g_reaper_part3_local_pos);
    sceVu0CopyVector(&slot->pose.position.x, position);
    pppSetMatrix(slot);
    sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppCameraMatrix, g_pppWorldMatrix);
    sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
    SelectParticleHeap(&g_particle_heap_mgr);
    if (_pppRunPart(slot, PARTICLE_STEP_CALLBACKS) != 0) {
        SelectParticleHeap(&g_particle_heap_mgr);
        _pppAllFreePObject(slot);
        SelectParticleHeap(&g_particle_heap_mgr);
        _pppStartPart(slot, 0x1000, PARTICLE_PART(particle_data->parts, REAPER_PARTICLE_LIGHT), 1);
    }
    if (g_hits_done != 0) {
        if (FadeParticleAlpha(slot, 0x88) <= 0) {
            return 0;
        }
    }
    return 1;
}
