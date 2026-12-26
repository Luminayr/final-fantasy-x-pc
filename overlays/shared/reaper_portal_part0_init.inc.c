/* Shared: the gate that the reaper comes from. */
#include "particle_runtime.h"
#include "ovl_resident.h"

extern float g_reaper_scale;
extern HeapCfg *particle_data;
extern HeapMgr g_particle_heap_mgr;
extern float g_reaper_anchor_pos[4];

int reaper_portal_part0_init(Slot80 *p)
{
    float s;

    StartParticlePart(p, &g_particle_heap_mgr, particle_data, REAPER_PARTICLE_PORTAL);
    sceVu0CopyVector(&p->pose.position.x, g_reaper_anchor_pos);
    {
        float y = p->pose.position.y + 1.0f;
        float f = g_reaper_scale;

        int one = 1;
        p->pose.angles[3] = one;
        p->pose.angles[0] = 0;
        p->pose.angles[1] = 0;
        p->pose.position.y = y;
        p->pose.angles[2] = 0;
        s = f * 0.057000000000000005;
    }
    p->pose.scale[2] = p->pose.scale[1] = p->pose.scale[0] = s;
    p->pose.scale[3] = 1.0f;
    return 1;
}
