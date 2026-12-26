#include "particle_runtime.h"
#include "p8_api.h"
#include "externs.h"

extern HeapCfg *g_particle_cfg;
extern HeapMgr g_particle_heap_mgr;
extern Slot80 g_hit_parts[];
struct Chr;
struct Vec4;
extern struct Chr *g_monster2_chr;
extern struct Chr *g_monster3_chr;
extern int g_effect_frame;
extern char g_msg_s2_hit_init[];

extern void Ch_ElemGetPos(struct Chr *chr, int bone, struct Vec4 *in, struct Vec4 *out);

int ss_liki_hit_init(Slot80 *part)
{
    effect_debug_log(g_msg_s2_hit_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SS_LIKI_PARTICLE_HIT);
    part->pose.position.x = 0.0f;
    part->pose.position.y = 0.0f;
    part->pose.position.z = 0.0f;
    part->pose.position.w = 1.0f;
    part->pose.angles[0] = 0;
    part->pose.angles[1] = 0;
    part->pose.angles[2] = 0;
    part->pose.angles[3] = 1;
    part->pose.scale[2] = part->pose.scale[1] = part->pose.scale[0] = 0.0625f;
    part->pose.scale[3] = 1.0f;
    if (part - g_hit_parts == 0) {
        Ch_ElemGetPos(g_monster2_chr, 5, 0, &part->pose.position);
    } else {
        Ch_ElemGetPos(g_monster3_chr, 5, 0, &part->pose.position);
    }
    return 1;
}
