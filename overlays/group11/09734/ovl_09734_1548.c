#include "looping_particle.h"
#include "common.h"

extern float g_curse_part_scale;
extern struct Chr *g_target_chr;


s32 doom_target_curse_part1_init(Slot80 *slot) {
    float scale;

    StartParticlePart(slot, &g_particle_heap_mgr, g_particle_cfg, 1);
    Ch_OptposGet(g_target_chr, 0x10, &slot->pose.position);
    scale = g_curse_part_scale;
    SetPartAngles(slot, 0, 0, 0);
    SetPartScale(slot, scale);
    return 1;
}
