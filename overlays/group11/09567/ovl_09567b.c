/* Effect 09567: effect of an event outside of Home with two monsters; no battle command uses it. The event script
 * drives it: while effect flag 0 is set a timeline runs, flag 1 ends the effect. From frame 20 on, eleven hit
 * particles start 5 frames apart on nodes of the first monster, and a flash particle repeats at a fixed point together
 * with a flickering point light, which is enabled for the second monster. The hit particles are in ovl_09567a.c. */
#include "ffx/particle_step.h"
#include "ffx/oef2.h"
#include "timed_effect.h"
#include "particle_runtime.h"

#include "ovl_vec_helpers.h"
#include "ovl_resident.h"
#include "home_outside_particles.h"
extern int g_cue_done;
extern int g_ready_sent;
extern int g_motion_ready;
extern u8 *g_particle_heap_buf;
extern u8 *g_ppp_packet_buf;
extern int g_effect_id;
extern Oef2Hdr *g_effect_oef2;
extern HeapCfg *g_particle_cfg;
extern HeapMgr g_particle_heap_mgr;
extern struct Chr *g_monster1_chr;
extern struct Chr *g_monster2_chr;
extern char g_msg_monster2[];
extern float g_flash_light_radius_curve[];
extern char g_msg_rate[];
extern char g_msg_monster1[];
struct Chr *AtelGetCharHandleFromBindPC2(int);
extern int g_effect_frame;
extern TtRing g_tt_scene;
extern TtEnt g_effect_timeline[];
extern PppPropOps g_particle_prop_ops[];
extern struct Oef2Hdr g_effect_oef2_data;
extern u8 g_work_mem[];
extern char g_msg_s1_flash_close[];
extern char g_msg_op_effect_init[];
extern char g_msg_s0_time[];
extern char g_msg_effect_terminate_time[];

extern float g_pppWorldMatrix[4][4];
extern float g_pppCameraMatrix[4][4];
extern float g_pppWorldViewMatrix[4][4];
extern float g_pppScreenMatrix[4][4];
extern float g_pppWorldScreenMatrix[4][4];
extern u8 *g_pppPacketPtr;

#define PARTICLE_HEAP_SIZE 0x80000   /* the packets follow behind it */

int effect_debug_log(char *fmt, ...);
void effect_debug_error(char *fmt, ...);
int effect_debug_screen_print(char *fmt, ...);
void effect_debug_screen_locate(int a, int b);
int timed_effect_ring_update(TtRing *r);

int home_outside_part1_update(Slot80 *slot)
{
    float scale = 0.1f;

    Sg_PLightDefine(0, 19.899818420410156f, -12.199919700622559f, 49.399810791015625f, (float)(int)(g_flash_light_radius_curve[g_tt_scene.frame] * scale), 200, 128, 128, 0);
    Ch_PLightSetEnable(g_monster2_chr, 1);
    effect_debug_screen_locate(32, 27);
    effect_debug_screen_print(g_msg_rate, (int)(g_flash_light_radius_curve[g_tt_scene.frame] * scale));
    pppSetMatrix(slot);
    sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppCameraMatrix, g_pppWorldMatrix);
    sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    if (_pppRunPart(slot, PARTICLE_STEP_CALLBACKS) != 0) {
        g_PppCurrentHeapMgr = &g_particle_heap_mgr;
        _pppAllFreePObject(slot);
        StartParticlePart(slot, &g_particle_heap_mgr, g_particle_cfg, HOME_OUTSIDE_PARTICLE_FLASH);
    }
    return 1;
}

int home_outside_part1_end(Slot80 *slot)
{
    effect_debug_log(g_msg_s1_flash_close, g_effect_frame);
    Sg_PLightDispose();
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    _pppAllFreePObject(slot);
    return 1;
}

int home_outside_init(int id)
{
    u8 *base;
    HeapCfg *config;

    effect_debug_log(g_msg_op_effect_init);
    base = g_work_mem;
    g_particle_heap_buf = base;
    g_ppp_packet_buf = base + PARTICLE_HEAP_SIZE;
    g_effect_id = id;
    g_effect_oef2 = &g_effect_oef2_data;
    op_oef2_set2(g_effect_oef2);
    op_oef2_tex_clut_cue_multi(g_effect_oef2, 0, 1000, OEF2_USER_TIMED_EFFECT);
    g_particle_cfg = op_oef2_a_get(g_effect_oef2, OEF2_TABLE_PARTICLES, 0);
    _pppInitData(g_particle_cfg, g_particle_prop_ops);
    pppInitEnv(&g_particle_heap_mgr, g_particle_cfg, g_particle_heap_buf, PARTICLE_HEAP_SIZE);
    config = g_particle_cfg;
    BindParticleResources(&g_particle_heap_mgr, config);
    timed_effect_ring_init(&g_tt_scene, g_effect_timeline, 12);
    g_monster1_chr = AtelGetCharHandleFromBindPC2(20);
    if (g_monster1_chr == 0) {
        effect_debug_error(g_msg_monster1);
    }
    g_monster2_chr = AtelGetCharHandleFromBindPC2(21);
    if (g_monster2_chr == 0) {
        effect_debug_error(g_msg_monster2);
    }
    return 1;
}

int effect_release_stub(void)
{
    return 1;
}

int effect_callback08_stub(void)
{
    return 1;
}

#define SHARED_FN timed_effect_ready_poll
#define SHARED_S1 g_cue_done
#define SHARED_S2 g_ready_sent
#define SHARED_S3 g_effect_id
#define SHARED_S4 g_motion_ready
#include "shared/func_01B010A0_09299.inc.c"
#undef SHARED_FN
#undef SHARED_S1
#undef SHARED_S2
#undef SHARED_S3
#undef SHARED_S4

#define SHARED_FN timed_effect_atel_main_update
#define SHARED_S1 g_motion_ready
#define SHARED_S2 g_particle_heap_mgr
#define SHARED_S3 g_ppp_packet_buf
#define SHARED_S4 effect_debug_screen_locate
#define SHARED_S5 effect_debug_screen_print
#define SHARED_S6 g_msg_s0_time
#define SHARED_S7 g_tt_scene
#define SHARED_S8 timed_effect_ring_update
#define SHARED_S9 timed_effect_ring_end_quiet
#define SHARED_S10 effect_debug_log
#define SHARED_S11 g_msg_effect_terminate_time
#define SHARED_S12 g_effect_frame
#define SHARED_S13 g_effect_id
#include "shared/func_01B00990_09337.inc.c"
#undef SHARED_FN
#undef SHARED_S1
#undef SHARED_S2
#undef SHARED_S3
#undef SHARED_S4
#undef SHARED_S5
#undef SHARED_S6
#undef SHARED_S7
#undef SHARED_S8
#undef SHARED_S9
#undef SHARED_S10
#undef SHARED_S11
#undef SHARED_S12
#undef SHARED_S13

int effect_callback3c_stub(void)
{
    return 1;
}

int effect_optional_callbacks_stub(void)
{
    return 1;
}

#include "effect_debug_output.inc.c"

void effect_debug_unused_1(void)
{
}

void effect_debug_unused_2(void)
{
}

void effect_debug_screen_locate(int a, int b)
{
}

#include "timed_effect_ring_debug_init.inc.c"
