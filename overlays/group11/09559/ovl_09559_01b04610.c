/* Effect 09559 (Delta Attack): starts one particle of the scene at a place, with its angles and its size, and runs
 * it for one frame. */
#include "particle_runtime.h"
#include "particle_slot_pose.h"
#include "ffx/particle_step.h"
#include "oef_overlay.h"

extern HeapMgr g_particle_heap_mgr;
extern HeapCfg g_particle_cfg_data;

void scene_ppp_start_part(Slot80 *slot, int id,
    float x, float y, float z, float rx, float ry, float rz,
    float sx, float sy, float sz)
{
    StartParticlePart(slot, &g_particle_heap_mgr, &g_particle_cfg_data, id);
    SetSlotTransform(slot, x, y, z, rx, ry, rz, sx, sy, sz);
}

void scene_ppp_step_part(Slot80 *slot)
{
    if (slot->slotIndex != 0) {
        pppSetMatrix(slot);
        sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppCameraMatrix, g_pppWorldMatrix);
        sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
        g_PppCurrentHeapMgr = &g_particle_heap_mgr;
        if (_pppRunPart(slot, PARTICLE_STEP_CALLBACKS) != 0) {
            slot->slotIndex = 0;
        }
    }
}
