#include "particle_runtime.h"
#include "particle_slot_pose.h"
#include "ffx/particle_step.h"
#include "oef_overlay.h"
#include "ovl_resident.h"

extern HeapMgr g_particle_heap_mgr;
extern HeapCfg g_particle_cfg_data;

#include "shared/particle_slot.inc.c"

void particle_slot_update_view_space(Slot80 *slot)
{
    pppSetMatrix(slot);
    sceVu0CopyMatrix(g_pppWorldViewMatrix, g_pppWorldMatrix);
    sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    if (_pppRunPart(slot, PARTICLE_STEP_CALLBACKS) != 0) {
        slot->slotIndex = 0;
    }
}

void effect_cue_tex_clut_all(struct Oef2Hdr *res)
{
    op_oef2_set2(res);
    op_oef2_tex_clut_cue_multi(res, 0, 1000, 0x100);
}
