/* Effect 09534: a small event effect that no battle command uses. It plays one splash of particles at a fixed place
 * on the map, 40 frames after the event script sets effect flag 0. Flag 1 ends the effect. */
#include "ffx/oef2.h"
#include "timed_effect.h"

#include "ovl_vec_helpers.h"
#include "ovl_resident.h"
#include "particle_slot_pose.h"
#include "looping_particle.h"
#include "particle_scene_setup.h"
extern int g_cue_done;
extern int g_ready_sent;
extern int g_motion_ready;
extern Slot80 g_splash_part;
extern struct Chr *g_wakka_chr;
extern char g_msg_splash_hd[];
struct Chr *AtelGetCharHandleFromBindPC2(int);
extern int g_effect_frame;
extern TtRing g_tt_scene;
extern TtEnt g_effect_timeline[];
extern char g_msg_splash_close[];
extern char g_msg_effect_init[];
extern char g_msg_frame[];
extern char g_msg_effect_terminate_time[];

extern u8 *g_pppPacketPtr;

int effect_debug_log(char *fmt, ...);
void effect_debug_error(char *fmt, ...);
int effect_debug_screen_print(char *fmt, ...);
void effect_debug_screen_locate(int a, int b);
void timed_effect_ring_init(TtRing *r, TtEnt *tbl, int n);
int timed_effect_ring_update(TtRing *r);
int timed_effect_ring_end_quiet(TtRing *r);

int effect_unused_stub_return_1(void)
{
    return 1;
}

int ss_liki_splash_part0_start(void)
{
    Slot80 *p = &g_splash_part;

    StartParticlePart(p, &g_particle_heap_mgr, g_particle_cfg, 0);
    SetPartPosition(p, 76.98819f, 1.879391f, 289.65958f);
    SetPartAngles(p, 0, -0x4E00, 0);
    SetPartScale(p, 0.121002f);
    return 1;
}

int ss_liki_splash_part0_update(void)
{
    return RunPart(&g_splash_part);
}

int ss_liki_splash_part0_end(void)
{
    effect_debug_log(g_msg_splash_close, g_effect_frame);
    return FreePart(&g_splash_part);
}

int ss_liki_splash_init(int effectId)
{
    effect_debug_log(g_msg_effect_init);
    SetupSceneParticles(effectId);
    timed_effect_ring_init(&g_tt_scene, g_effect_timeline, 1);
    g_wakka_chr = AtelGetCharHandleFromBindPC2(4);
    if (g_wakka_chr == 0) {
        effect_debug_error(g_msg_splash_hd);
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

#include "shared/timed_effect_ready_poll_ungated.inc.c"

#define SHARED_FN timed_effect_atel_main_update
#define SHARED_S1 g_motion_ready
#define SHARED_S2 g_particle_heap_mgr
#define SHARED_S3 g_ppp_packet_buf
#define SHARED_S4 effect_debug_screen_locate
#define SHARED_S5 effect_debug_screen_print
#define SHARED_S6 g_msg_frame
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

void func_01B00B70(void)
{
}

void func_01B00B78(void)
{
}

void effect_debug_screen_locate(int a, int b)
{
}

#define TT_RING_STR_END g_msg_tt_scene_end
#include "timed_effect_ring_debug_init.inc.c"
