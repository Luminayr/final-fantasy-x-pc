/* Effect 09531: starts the heading at its fixed place, "s0_heading" in the log texts. */
#include "particle_runtime.h"
#include "p8_api.h"
#include "externs.h"

extern int g_effect_frame;
extern HeapCfg *g_particle_cfg;
extern HeapMgr g_particle_heap_mgr;
extern char g_msg_s0_heading_init[];

void besaid_swim_part1_start(Slot80 *part)
{
    effect_debug_log(g_msg_s0_heading_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, BESAID_SWIM_PARTICLE_HEADING);
    part->pose.position.x = -182.49248f;
    part->pose.position.y = -15.108843f;
    part->pose.position.z = -265.34714f;
    part->pose.position.w = 1.0f;
    part->pose.angles[0] = -0x400;
    part->pose.angles[1] = 0;
    part->pose.angles[2] = 0;
    part->pose.angles[3] = 1;
    part->pose.scale[0] = 0.111496f;
    part->pose.scale[1] = 0.111496f;
    part->pose.scale[2] = 0.111496f;
    part->pose.scale[3] = 1.0f;
}
