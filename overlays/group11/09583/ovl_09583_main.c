/* Effect 09583: the two particle parts of the scene. "genko" plays at a fixed place and stops at frame 31 of the
 * second timeline. "storm" first loads its own resource file, sets the particle heap up again and then starts at the
 * other place. */
#include "particle_step.h"
#include "p8_particle_setup.h"
#include "looping_particle.h"

#include "ovl_resident.h"
#include "p8_api.h"
#include "timed_effect.h"

extern PppPropOps g_storm_particle_prop_ops[];
extern u8 *g_particle_heap_buf;
extern struct Oef2Hdr *g_effect_oef2;
extern HeapCfg *g_storm_particle_cfg;
extern Slot80 g_storm_part;
extern int g_effect_frame;
extern TtRing g_s2_tt_scene;
extern char g_msg_s1_genko_init[];
extern char g_msg_s1_genko_close[];
extern char g_msg_s2_storm_init[];
extern char g_msg_s1_storm_close[];
extern struct Oef2Hdr g_storm_oef2_data;

int effect_unused_stub_return_1(void)
{
    return 1;
}

void evrae_pyreflies_part0_start(Slot80 *o)
{
    effect_debug_log(g_msg_s1_genko_init, g_effect_frame);
    StartParticlePart(o, &g_particle_heap_mgr, g_particle_cfg, 0);
    SetPartPosition(o, 977.0f, -31.0f, -1463.5f);
    SetPartAngles(o, 0, 0x8400, 0);
    SetPartScale(o, 0.0625f);
}

int evrae_pyreflies_part0_update(Slot80 *o)
{
    pppSetMatrix(o);
    sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppCameraMatrix, g_pppWorldMatrix);
    sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    if (_pppRunPart(o, PARTICLE_STEP_CALLBACKS) != 0) {
        return 0;
    }
    return g_s2_tt_scene.frame != 0x1F;
}

int evrae_pyreflies_part0_end(Slot80 *o)
{
    effect_debug_log(g_msg_s1_genko_close, g_effect_frame);
    return FreePart(o);
}

void evrae_pyreflies_part1_start(void)
{
    HeapCfg *c;

    effect_debug_log(g_msg_s2_storm_init, g_effect_frame);
    g_effect_oef2 = &g_storm_oef2_data;
    op_oef2_set2(&g_storm_oef2_data);
    op_oef2_tex_clut_cue_multi(g_effect_oef2, 0, 1000, OEF2_USER_TIMED_EFFECT);
    op_oef2_tex_clut_cue_trans(OEF2_USER_TIMED_EFFECT);
    g_storm_particle_cfg = P8ParticleConfig(g_effect_oef2, 0);
    _pppInitData(g_storm_particle_cfg, g_storm_particle_prop_ops);
    pppInitEnv(&g_particle_heap_mgr, g_storm_particle_cfg, g_particle_heap_buf, 0x80000);
    c = g_storm_particle_cfg;
    BindParticleResources(&g_particle_heap_mgr, c);
    StartParticlePart(&g_storm_part, &g_particle_heap_mgr, c, 0);
    SetPartPosition(&g_storm_part, 1153.0f, -30.0f, -1444.0f);
    SetPartAngles(&g_storm_part, 0, 0, 0);
    SetPartScale(&g_storm_part, 0.1f);
}

int evrae_pyreflies_part1_update(void)
{
    return RunPart(&g_storm_part);
}

int evrae_pyreflies_part1_end(void)
{
    effect_debug_log(g_msg_s1_storm_close, g_effect_frame);
    return FreePart(&g_storm_part);
}
