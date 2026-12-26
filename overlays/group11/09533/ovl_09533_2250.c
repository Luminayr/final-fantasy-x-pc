#include "particle_runtime.h"
#include "p8_api.h"
#include "ovl_resident.h"
#include "externs.h"

extern HeapCfg *g_particle_cfg;
extern HeapMgr g_particle_heap_mgr;
extern Slot80 g_splash_parts[];
struct Chr;
extern struct Chr *g_tidus_chr;
extern int g_effect_frame;
extern char g_msg_s0_splash_init[];

struct Chr;
struct Vec4;

int ss_liki_splash_init(Slot80 *part)
{
    effect_debug_log(g_msg_s0_splash_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SS_LIKI_PARTICLE_SPLASH);
    part->pose.position.x = 0.0f;
    part->pose.position.y = 0.0f;
    part->pose.position.z = 0.0f;
    part->pose.position.w = 1.0f;
    part->pose.angles[0] = 0;
    part->pose.angles[1] = 0;
    part->pose.angles[2] = 0;
    part->pose.angles[3] = 1;
    part->pose.scale[2] = part->pose.scale[1] = part->pose.scale[0] = 0.1724999994f;
    part->pose.scale[3] = 1.0f;
    Ch_ElemGetPos(g_tidus_chr, 0x25, 0, &part->pose.position);
    switch (part - g_splash_parts) {
    case 0: /* where Tidus is now */
        break;
    case 1:
        part->pose.position.x = -19.43784142f;
        part->pose.position.y = -106.4545898f;
        part->pose.position.z = -119.1160812f;
        part->pose.position.w = 1.0f;
        break;
    case 2:
        part->pose.position.x = -19.43784142f;
        part->pose.position.y = -106.4545898f;
        part->pose.position.z = -126.1160736f;
        part->pose.position.w = 1.0f;
        break;
    case 3:
        part->pose.position.x = -18.74062538f;
        part->pose.position.y = -107.749321f;
        part->pose.position.z = -121.3746033f;
        part->pose.position.w = 1.0f;
        break;
    }
    return 1;
}
