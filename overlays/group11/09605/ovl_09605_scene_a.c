/* Effect 09605: one looping particle part at a fixed point of the map, for an event scene; the log strings call it
 * "s1_flash". It gets a fixed color every frame and starts again whenever it ends. The event script drives it with
 * two effect flags: flag 0 shows the part, flag 1 removes it and ends the effect. The update function that reads the
 * flags is in ovl_09605_scene_b.c. */
#include "ffx/particle_step.h"
/* EE battle-effect overlay 09605: byte-exact C.
 * .text 0x01B006F0..0x01B00A70.
 */
#include "ffx/oef2.h"
#include "timed_effect.h"
#include "particle_runtime.h"

#include "ovl_resident.h"
#include "particle_slot_pose.h"
#include "ovl_globals.h"
#include "p8_api.h"
extern PppPropOps g_particle_prop_ops[];
extern TtEnt g_effect_timeline[];
extern float g_flash_color[4];
extern u8 *g_particle_heap_buf;
extern u8 *g_ppp_packet_buf;
extern int g_effect_id;
extern struct Oef2Hdr *g_effect_oef2;
extern HeapCfg *g_particle_cfg;
extern HeapMgr g_particle_heap_mgr;
extern int g_effect_frame;
extern TtRing g_tt_scene;
extern char g_msg_s1_flash_init[];
extern char g_msg_col[];
extern char g_msg_s1_flash_close[];
extern char g_msg_op_effect_init[];
extern struct Oef2Hdr g_effect_oef2_data;
extern u8 g_work_mem[];

void luca_harbor_flash_init(Slot80 *part)
{
    effect_debug_log(g_msg_s1_flash_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, 0);
    SetPartPosition(part, -1561.0f, -4210.1997f, -171.0f);
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 4.949391f);
    effect_debug_log(g_msg_col, part->scale[0]);
    effect_debug_log(g_msg_col, part->scale[1]);
    effect_debug_log(g_msg_col, part->scale[2]);
    effect_debug_log(g_msg_col, part->scale[3]);
}

int luca_harbor_flash_update(Slot80 *part)
{
    part->scale[0] = (int)g_flash_color[0];
    part->scale[1] = (int)g_flash_color[1];
    part->scale[2] = (int)g_flash_color[2];
    part->scale[3] = (int)g_flash_color[3];
    pppSetMatrix(part);
    sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppCameraMatrix, g_pppWorldMatrix);
    sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    if (_pppRunPart(part, PARTICLE_STEP_CALLBACKS) != 0) {
        g_PppCurrentHeapMgr = &g_particle_heap_mgr;
        _pppAllFreePObject(part);
        StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, 0);
    }
    return 1;
}

int luca_harbor_flash_close(Slot80 *part)
{
    effect_debug_log(g_msg_s1_flash_close, g_effect_frame);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    _pppAllFreePObject(part);
    return 1;
}

int luca_harbor_effect_init(int effectId)
{
    effect_debug_log(g_msg_op_effect_init);
    g_particle_heap_buf = g_work_mem;
    g_ppp_packet_buf = g_particle_heap_buf + 0x80000;
    g_effect_id = effectId;
    g_effect_oef2 = &g_effect_oef2_data;
    op_oef2_set2(&g_effect_oef2_data);
    op_oef2_tex_clut_cue_multi(g_effect_oef2, 0, 0x3E8, OEF2_USER_TIMED_EFFECT);
    g_particle_cfg = op_oef2_a_get(g_effect_oef2, OEF2_TABLE_PARTICLES, 0);
    _pppInitData(g_particle_cfg, g_particle_prop_ops);
    pppInitEnv(&g_particle_heap_mgr, g_particle_cfg, g_particle_heap_buf, 0x80000);
    BindParticleResources(&g_particle_heap_mgr, g_particle_cfg);
    timed_effect_ring_init(&g_tt_scene, g_effect_timeline, 1);
    return 1;
}
