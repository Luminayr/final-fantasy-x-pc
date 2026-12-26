/* Shared: starts a particle at a place with an angle and a size, and moves it while its slot is in use. */
#include "particle_runtime.h"
#include "particle_slot_pose.h"
#include "ffx/particle_step.h"
#include "oef_overlay.h"

extern HeapMgr g_particle_heap_mgr;
extern HeapCfg g_particle_cfg_data;

void particle_slot_start_transform(Slot80 *slot, int part,
    float x, float y, float z, float rx, float ry, float rz,
    float sx, float sy, float sz)
{
    StartParticlePart(slot, &g_particle_heap_mgr, &g_particle_cfg_data, part);
    SetSlotTransform(slot, x, y, z, rx, ry, rz, sx, sy, sz);
}

void particle_slot_update_active(Slot80 *slot)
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
