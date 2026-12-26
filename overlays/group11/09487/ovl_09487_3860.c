/* Effect 09487 (Death Fury): starts a particle at a place, in the size of the reaper and the target. */
#include "particle_runtime.h"
#include "ovl_resident.h"
#include "reaper_particles.h"

extern float g_reaper_scale;
extern float g_target_part_scale;
extern HeapCfg *particle_data;
extern HeapMgr g_particle_heap_mgr;

int death_fury_ppp_start_part(Slot80 *part, float *pos)
{
    float scale;

    StartParticlePart(part, &g_particle_heap_mgr, particle_data, REAPER_PARTICLE_TARGET);
    sceVu0CopyVector(&part->pose.position.x, pos);
    part->pose.angles[0] = 0;
    scale = g_reaper_scale * g_target_part_scale;
    part->pose.angles[3] = 1;
    part->pose.scale[3] = 1.0f;
    part->pose.angles[1] = 0;
    part->pose.angles[2] = 0;
    part->pose.scale[0] = scale;
    part->pose.scale[1] = scale;
    part->pose.scale[2] = scale;
    return 1;
}
