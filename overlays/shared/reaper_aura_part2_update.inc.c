/* Shared: one frame of the aura of the reaper. */
#include "particle_step.h"
#include "particle_runtime.h"

#include "ovl_resident.h"
extern float g_reaper_scale;
extern float g_aura_scale;
extern float g_aura_offset_y;
extern HeapCfg *particle_data;
extern HeapMgr g_particle_heap_mgr;
extern float g_reaper_anchor_pos[4];
extern int g_hits_done;

extern float g_pppWorldMatrix[4][4];
extern float g_pppCameraMatrix[4][4];
extern float g_pppWorldViewMatrix[4][4];
extern float g_pppScreenMatrix[4][4];
extern float g_pppWorldScreenMatrix[4][4];

int reaper_aura_part2_update(Slot80 *slot)
{
    float scale;
    float offset_y;

    sceVu0CopyVector(&slot->pose.position.x, g_reaper_anchor_pos);
    offset_y = g_aura_offset_y;
    scale = g_reaper_scale * g_aura_scale;
    slot->pose.position.y += offset_y;
    slot->pose.scale[2] = slot->pose.scale[1] = slot->pose.scale[0] = scale;
    slot->pose.scale[3] = 1.0f;
    pppSetMatrix(slot);
    sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppCameraMatrix, g_pppWorldMatrix);
    sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
    SelectParticleHeap(&g_particle_heap_mgr);
    if (_pppRunPart(slot, PARTICLE_STEP_CALLBACKS) != 0) {
        SelectParticleHeap(&g_particle_heap_mgr);
        _pppAllFreePObject(slot);
        SelectParticleHeap(&g_particle_heap_mgr);
        _pppStartPart(slot, 0x1000, PARTICLE_PART(particle_data->parts, REAPER_PARTICLE_AURA), 1);
    }
    if (g_hits_done != 0) {
        if (FadeParticleAlpha(slot, 0x88) <= 0) {
            return 0;
        }
    }
    return 1;
}
