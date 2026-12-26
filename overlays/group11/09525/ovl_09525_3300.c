#include "particle_runtime.h"
#include "particle_slot_pose.h"
#include "ffx/particle_step.h"
#include "oef_overlay.h"
#include "externs.h"
#include "ovl_resident.h"

extern int g_cue_done;
extern int g_ready_sent;
extern HeapMgr g_particle_heap_mgr;
extern HeapCfg g_particle_cfg_data;

int salvage_sin_ready_check(void)
{
    if (g_cue_done == 0) {
        if (op_et_cue_busy_check(g_effect_id) != 0) {
            return 0;
        }
        g_cue_done++;
    }
    if (g_ready_sent == 0) {
        g_ready_sent = 1;
        MsEffectReady(g_effect_id, 0);
    }
    if (g_motion_ready == 0) {
        if (MsEffectMotionLevel(g_effect_id) <= 0) {
            return 0;
        }
        g_motion_ready++;
    }
    return 0;
}

#include "shared/particle_slot.inc.c"

void salvage_sin_step_part_world(Slot80 *slot)
{
    pppSetMatrix(slot);
    sceVu0CopyMatrix(g_pppWorldViewMatrix, g_pppWorldMatrix);
    sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    if (_pppRunPart(slot, PARTICLE_STEP_CALLBACKS) != 0) {
        slot->slotIndex = 0;
    }
}
