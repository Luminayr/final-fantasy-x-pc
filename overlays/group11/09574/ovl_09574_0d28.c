#include "particle_runtime.h"
#include "externs.h"
#include "ovl_resident.h"

extern HeapCfg *g_particle_cfg;
extern HeapMgr g_particle_heap_mgr;
extern struct Chr *g_target_chr;
extern s32 g_stone_inflicted;

struct Chr;
struct PtrHolder8;

int blaster_hit_part_start(Slot80 *part)
{
    float scale;
    s32 stoneInflicted;
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, 0);
    Ch_OptposGet(g_target_chr, 0x10, &part->pose.position.x);

    scale = g_hit_part_scale;
    stoneInflicted = g_stone_inflicted;
    part->pose.scale[0] = scale;
    part->pose.scale[1] = scale;
    part->pose.scale[2] = scale;
    part->pose.scale[3] = 1.0f;
    part->pose.angles[0] = 0;
    part->pose.angles[1] = 0;
    part->pose.angles[2] = 0;
    part->pose.angles[3] = 1;

    if (stoneInflicted != 0) {
        op_oef2_se_3d_on(g_hit_sound_cue, &part->pose.position.x, 0x100);
    }
    return 1;
}
