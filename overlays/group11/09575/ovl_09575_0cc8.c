#include "particle_runtime.h"
#include "ovl_resident.h"
#include "ffx/oef2.h"

/* DEBT(TYPE): two single values, declared as arrays: only an element has a type for gcc's alias analysis (6 and more off as scalars). */
extern float g_hit_part_scale[];
extern Oef2SoundCue *g_hit_sound_cue;
extern HeapCfg *g_particle_cfg;
extern HeapMgr g_particle_heap_mgr;
extern sptr g_target_chr[];
extern int g_death_inflicted;
extern float g_hit_pos[];

struct Chr;
struct PtrHolder8;

int blaster_hit_part_start(Slot80 *part)
{
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, 0);
    Ch_OptposGet((struct Chr *)g_target_chr[0], 0x10, &part->pose.position.x);
    {

        sptr actor;
        float partScale = g_hit_part_scale[0];
        part->pose.angles[3] = 1;
        actor = g_target_chr[0];
        part->pose.scale[3] = 1.0f;
        part->pose.scale[0] = partScale;
        part->pose.scale[1] = partScale;
        part->pose.angles[0] = 0;
        part->pose.angles[1] = 0;
        part->pose.angles[2] = 0;
        part->pose.scale[2] = partScale;
        Ch_OptposGet((struct Chr *)actor, 0x10, g_hit_pos);
    }
    if (g_death_inflicted != 0) {
        op_oef2_se_3d_on(g_hit_sound_cue, g_hit_pos, 0x100);
    }
    return 1;
}
