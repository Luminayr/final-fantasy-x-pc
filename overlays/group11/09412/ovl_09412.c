/* Effect 09412: bubbles at a fixed place of an event scene; the log text of its end function calls them s1_bubble,
 * and no command uses this effect. It is one particle part in a timed list with a single entry. The event script
 * controls it by effect flags: the particles run while flag 0 is set, and flag 1 closes the list and ends the
 * effect. */
#include "ffx/oef2.h"
#include "timed_effect.h"
#include "looping_particle.h"
#include "particle_scene_setup.h"

#include "ovl_vec_helpers.h"
extern int g_cue_done;
extern int g_ready_sent;
extern int g_motion_ready;
extern Slot80 g_bubble_part;
extern int g_effect_frame;
extern TtRing g_tt_scene;
extern TtEnt g_effect_timeline[];
extern char g_msg_bubble_close[];
extern char g_msg_effect_init[];
extern char g_msg_time[];
extern char g_msg_effect_terminate_time[];

extern u8 *g_pppPacketPtr;

int effect_debug_log(char *fmt, ...);
int effect_debug_screen_print(char *fmt, ...);
void effect_debug_screen_locate(int a, int b);
int timed_effect_ring_update(TtRing *r);

int effect_unused_stub_return_1(void)
{
    return 1;
}

int extractor_bubbles_part0_start(void)
{
    Slot80 *p = &g_bubble_part;

    StartParticlePart(p, &g_particle_heap_mgr, g_particle_cfg, 0);
    SetPartPosition(p, 13.0f, 70.0f, -57.0f);
    SetPartAngles(p, -0x1600, 0, 0);
    SetPartScale(p, 0.2804970145f);
    HOST_ONLY(return 0;)
}

int extractor_bubbles_part0_update(void)
{
    return RunPart(&g_bubble_part);
}

int extractor_bubbles_part0_end(void)
{
    effect_debug_log(g_msg_bubble_close, g_effect_frame);
    return FreePart(&g_bubble_part);
}

int timed_effect_single_ring_init(int effectId)
{
    effect_debug_log(g_msg_effect_init);
    SetupSceneParticles(effectId);
    timed_effect_ring_init(&g_tt_scene, g_effect_timeline, 1);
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
#define SHARED_S6 g_msg_time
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

void func_01B00B80(void)
{
}

void func_01B00B88(void)
{
}

void effect_debug_screen_locate(int a, int b)
{
}

#include "timed_effect_ring_debug_init.inc.c"
