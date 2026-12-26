#include "ffx/particle_step.h"
/* Overlay 09567: start, frame and end of the hit particle, and the start of the flash. */
#include "timed_effect.h"
#include "particle_runtime.h"

#include "ovl_resident.h"
#include "particle_slot_pose.h"
#include "ovl_globals.h"
#include "p8_api.h"
#include "home_outside_particles.h"
extern HeapCfg *g_particle_cfg;
extern HeapMgr g_particle_heap_mgr;
extern Slot80 g_hit_parts[];
extern struct Chr *g_monster1_chr;
extern struct Chr *g_monster2_chr;
extern char g_msg_s1_hit_close[];
struct Chr;
extern int g_hit_joint_ids[];
extern int g_effect_frame;

extern float g_hit_random_vecs[][4];

int effect_unused_stub_return_1(void)
{
    return 1;
}

void home_outside_part0_start(Slot80 *p)
{
    int index = p - g_hit_parts;
    int i;
    StartParticlePart(p, &g_particle_heap_mgr, g_particle_cfg, HOME_OUTSIDE_PARTICLE_HIT);
    Ch_ElemGetPos(g_monster1_chr, g_hit_joint_ids[index], 0, &p->pose.position);
    SetPartAngles(p, 0, 0, 0);
    SetPartScale(p, 0.013197f);
    for (i = 0; i < 11; i++) {
        g_hit_random_vecs[i][0] = ((float)(rand() & 0x7FFF) / 32767.0f) * 1000.0f;
        g_hit_random_vecs[i][1] = ((float)(rand() & 0x7FFF) / 32767.0f) * 1000.0f;
        g_hit_random_vecs[i][2] = ((float)(rand() & 0x7FFF) / 32767.0f) * 1000.0f;
        g_hit_random_vecs[i][3] = 1.0f;
    }
}

int home_outside_part0_update(Slot80 *p)
{
    int index = p - g_hit_parts;
    Ch_ElemGetPos(g_monster1_chr, g_hit_joint_ids[index], 0, &p->pose.position);
    pppSetMatrix(p);
    sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppCameraMatrix, g_pppWorldMatrix);
    sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    return _pppRunPart(p, PARTICLE_STEP_CALLBACKS) == 0;
}
int home_outside_part0_end(Slot80 *p)
{
    effect_debug_log(g_msg_s1_hit_close, g_effect_frame);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    _pppAllFreePObject(p);
    return 1;
}

void home_outside_part1_start(Slot80 *p)
{
    float s;
    StartParticlePart(p, &g_particle_heap_mgr, g_particle_cfg, HOME_OUTSIDE_PARTICLE_FLASH);
    SetPartPosition(p, 19.899818f, -12.19992f, 49.39981f);
    SetPartAngles(p, 0, 0, 0);
    s = (float)((double)((((float)(rand() & 0x7FFF) / 32767.0f) - 0.5f) * 2.0f) * 0.037697 + 0.037697);
    SetPartScale(p, s);
    Sg_PLightAllocate(1);
    Sg_PLightDefine(0, 19.899818f, -12.19992f, 49.39981f, 1000.0f, 0xFF, 0, 0, 0);
    Ch_PLightSetEnable(g_monster2_chr, 1);
}
