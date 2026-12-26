#include "particle_runtime.h"
#include "ovl_resident.h"
#include "reaper_particles.h"

extern float g_reaper_scale;
extern float g_aura_scale;
extern float g_aura_offset_y;
extern HeapCfg *particle_data;
extern HeapMgr g_particle_heap_mgr;
extern float g_reaper_anchor_pos[4];

int reaper_aura_part2_init(Slot80 *part)
{
    float scale;
    float offsetY;

    StartParticlePart(part, &g_particle_heap_mgr, particle_data, REAPER_PARTICLE_AURA);
    sceVu0CopyVector(&part->pose.position.x, g_reaper_anchor_pos);
    offsetY = g_aura_offset_y;
    scale = g_reaper_scale * g_aura_scale;
    part->pose.position.y += offsetY;
    part->pose.angles[3] = 1;
    part->pose.scale[3] = 1.0f;
    part->pose.angles[0] = 0;
    part->pose.angles[1] = 0;
    part->pose.angles[2] = 0;
    part->pose.scale[0] = scale;
    part->pose.scale[1] = scale;
    part->pose.scale[2] = scale;
    return 1;
}
