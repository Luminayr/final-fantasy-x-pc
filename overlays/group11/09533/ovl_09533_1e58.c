#include "particle_runtime.h"
#include "p8_api.h"
#include "ovl_resident.h"
#include "externs.h"

extern HeapCfg *g_particle_cfg;
extern HeapMgr g_particle_heap_mgr;
extern Slot80 g_sin_parts[];
extern struct Chr *g_monster1_chr;
extern s32 g_effect_frame;
extern u8 g_msg_s4_sin_init[];

struct Chr;
struct Vec4;

int ss_liki_sin_init(Slot80 *part)
{
    float scale;

    effect_debug_log(g_msg_s4_sin_init, g_effect_frame);
    Ch_ElemGetPos(g_monster1_chr, 0x6E, 0, &part->pose.position);
    /* only the height comes from the bone */
    part->pose.position.x = 0.917477011680603f;
    part->pose.position.z = -28.732973098754883f;
    if (part - g_sin_parts == 0) {
        StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SS_LIKI_PARTICLE_SIN_0);
        scale = 0.1875f;
        part->pose.scale[2] = part->pose.scale[1] = part->pose.scale[0] = scale;
        part->pose.scale[3] = 1.0f;
    } else {
        StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SS_LIKI_PARTICLE_SIN_1);
        part->pose.position.y += -10.0f;
        part->pose.position.y += -10.0f;
        scale = 0.625f;
        part->pose.scale[2] = part->pose.scale[1] = part->pose.scale[0] = scale;
        part->pose.scale[3] = 1.0f;
    }
    part->pose.angles[0] = 0;
    part->pose.angles[1] = 0;
    part->pose.angles[2] = 0;
    part->pose.angles[3] = 1;
    return 1;
}
