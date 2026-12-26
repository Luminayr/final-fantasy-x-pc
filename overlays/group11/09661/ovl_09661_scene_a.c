/* Effect 09661: a particle effect that repeats at a fixed place of an event scene; the log strings call it s1_dead.
 * The init sets up a timed list with three copies of particle part 0, which start at frames 0, 97 and 195, and each
 * copy starts again when it has ended. The event script controls the list with two effect flags, read in
 * ovl_09661_scene_b.c: flag 0 lets it run, flag 1 stops it and ends the effect. */
/* EE battle-effect overlay 09661: byte-exact C.
 * .text 0x01B008A0..0x01B00BB4.
 * Shared vector/matrix, particle scene, and timed callback helpers.
 */
#include "ffx/oef2.h"
#include "timed_effect.h"
#include "looping_particle.h"

#include "ovl_resident.h"
#include "ovl_globals.h"
#include "p8_api.h"
extern u8 *g_particle_heap_buf;
extern u8 *g_ppp_packet_buf;
extern int g_effect_id;
extern Oef2Hdr *g_effect_oef2;
extern char g_msg_s1_dead_init[];
extern struct Chr *g_lulu_chr;
extern char g_msg_pc_lulu[];
struct Chr *AtelGetCharHandleFromBindPC2(int);
extern int g_effect_frame;
extern TtRing g_tt_scene;
extern TtEnt g_effect_timeline[];
extern PppPropOps g_particle_prop_ops[];
extern struct Oef2Hdr g_effect_oef2_data;
extern u8 g_work_mem[];
extern char g_msg_s1_dead_close[];
extern char g_msg_op_effect_init[];

int dome_death_dissolve_init(Slot80 *slot)
{
    effect_debug_log(g_msg_s1_dead_init, g_effect_frame);
    StartParticlePart(slot, &g_particle_heap_mgr, g_particle_cfg, 0);
    particle_pose_set(slot, 0.0f, 1e-06f, 9.799854f, 0.094598f);
    HOST_ONLY(return 0;)
}

int dome_death_dissolve_update(Slot80 *slot)
{
    pppSetMatrix(slot);
    sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppCameraMatrix, g_pppWorldMatrix);
    sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
    return RunLoopingPart(slot, 0);
}

int dome_death_dissolve_close(Slot80 *slot)
{
    effect_debug_log(g_msg_s1_dead_close, g_effect_frame);
    return FreePart(slot);
}

int dome_death_effect_init(int id)
{
    u8 *base;

    effect_debug_log(g_msg_op_effect_init);
    base = g_work_mem;
    g_particle_heap_buf = base;
    g_ppp_packet_buf = base + 0x80000;
    g_effect_id = id;
    g_effect_oef2 = &g_effect_oef2_data;
    op_oef2_set2(g_effect_oef2);
    op_oef2_tex_clut_cue_multi(g_effect_oef2, 0, 1000, OEF2_USER_TIMED_EFFECT);
    g_particle_cfg = op_oef2_a_get(g_effect_oef2, OEF2_TABLE_PARTICLES, 0);
    _pppInitData(g_particle_cfg, g_particle_prop_ops);
    pppInitEnv(&g_particle_heap_mgr, g_particle_cfg, g_particle_heap_buf, 0x80000);
    BindParticleResources(&g_particle_heap_mgr, g_particle_cfg);
    timed_effect_ring_init(&g_tt_scene, g_effect_timeline, 3);
    g_lulu_chr = AtelGetCharHandleFromBindPC2(5);
    if (g_lulu_chr == 0) {
        effect_debug_error(g_msg_pc_lulu);
    }
    return 1;
}
