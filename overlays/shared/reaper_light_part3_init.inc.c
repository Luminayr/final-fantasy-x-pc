/* Shared: the light in front of the reaper, 5 units below and 8.6 in front of his anchor. */
#include "particle_runtime.h"

extern float g_reaper_scale;
extern float g_reaper_part3_scale;
extern HeapCfg *particle_data;
extern HeapMgr g_particle_heap_mgr;
extern float g_reaper_anchor_pos[4];
extern float g_reaper_part3_local_pos[4];

extern void sceVu0CopyVector(void *, void *);

int reaper_light_part3_init(Slot80 *slot)
{
    float scale;

    StartParticlePart(slot, &g_particle_heap_mgr, particle_data, REAPER_PARTICLE_LIGHT);
    g_reaper_part3_local_pos[0] = 0.0f;
    g_reaper_part3_local_pos[1] = 4.999995231628418f;
    g_reaper_part3_local_pos[2] = -8.5999275f;
    g_reaper_part3_local_pos[3] = 1.0f;
    sceVu0CopyVector(&slot->pose.position.x, g_reaper_anchor_pos);
    scale = g_reaper_scale * g_reaper_part3_scale;
    slot->pose.scale[3] = 1.0f;
    slot->pose.angles[3] = 1;
    slot->pose.angles[0] = 0;
    slot->pose.angles[1] = 0;
    slot->pose.angles[2] = 0;
    slot->pose.scale[0] = scale;
    slot->pose.scale[1] = scale;
    slot->pose.scale[2] = scale;
    return 1;
}
