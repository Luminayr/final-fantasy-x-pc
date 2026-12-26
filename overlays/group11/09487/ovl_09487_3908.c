#include "particle_step.h"
#include "particle_runtime.h"
#include "ovl_resident.h"
#include "ovl_globals.h"

extern float g_reaper_scale;
extern float g_target_part_scale;
extern HeapMgr g_particle_heap_mgr;

int death_fury_ppp_step_part(Slot80 *part)
{
    part->pose.scale[2] = part->pose.scale[1] = part->pose.scale[0] = g_reaper_scale * g_target_part_scale;
    part->pose.scale[3] = 1.0f;
    pppSetMatrix(part);
    sceVu0MulMatrix(&g_pppWorldViewMatrix, &g_pppCameraMatrix, &g_pppWorldMatrix);
    sceVu0MulMatrix(&g_pppWorldScreenMatrix, &g_pppScreenMatrix, &g_pppWorldViewMatrix);
    SelectParticleHeap(&g_particle_heap_mgr);
    return _pppRunPart(part, PARTICLE_STEP_CALLBACKS) == 0;
}
