/* Effect 09416: event scene effect that shows a ripple at the base position of Tidus and, 37 frames later, a water
 * splash at a fixed place. Both are entries of one timeline, which starts on effect flag 0 of the event script and
 * ends the effect when it has run out. No battle command uses it. */
#include "ffx/oef2.h"
#include "timed_effect.h"
#include "looping_particle.h"
#include "particle_scene_setup.h"

#include "ovl_vec_helpers.h"
extern int g_cue_done;
extern int g_ready_sent;
extern int g_motion_ready;
extern struct Chr *g_wakka_chr;
extern struct Chr *g_tidus_chr;
extern char g_msg_hamon_close[];
extern char g_msg_pc_tidus[];
struct Chr;
void Ch_OptposGetBase(struct Chr *chr, void *dst);
extern char g_msg_pc_wakka[];
struct Chr *AtelGetCharHandleFromBindPC2(int);
extern int g_effect_frame;
extern TtRing g_tt_scene;
extern TtEnt g_effect_timeline[];
extern char g_msg_splash_close[];
extern char g_msg_effect_init[];
extern char g_msg_time[];
extern char g_msg_effect_terminate_time[];

extern u8 *g_pppPacketPtr;

int effect_debug_log(char *fmt, ...);
void effect_debug_error(char *fmt, ...);
int effect_debug_screen_print(char *fmt, ...);
void effect_debug_screen_locate(int a, int b);
int timed_effect_ring_update(TtRing *r);

int effect_unused_stub_return_1(void)
{
    return 1;
}

int besaid_wakka_ripple_init(Slot80 *p)
{
    StartParticlePart(p, &g_particle_heap_mgr, g_particle_cfg, 1);
    Ch_OptposGetBase(g_tidus_chr, &p->pose.position.x);
    p->pose.position.y -= 0.1f;
    SetPartAngles(p, 0, 0, 0);
    SetPartScale(p, 0.075f);
    HOST_ONLY(return 0;)
}

int besaid_wakka_ripple_update(Slot80 *p)
{
    return RunPart(p);
}

int besaid_wakka_ripple_close(Slot80 *p)
{
    effect_debug_log(g_msg_hamon_close, g_effect_frame);
    return FreePart(p);
}

int besaid_wakka_splash_init(Slot80 *p)
{
    StartParticlePart(p, &g_particle_heap_mgr, g_particle_cfg, 0);
    SetPartPosition(p, -398.3934631347656f, 54.521873474121094f, -412.9638671875f);
    SetPartAngles(p, 0, 0, 0);
    SetPartScale(p, 0.075f);
    HOST_ONLY(return 0;)
}

int besaid_wakka_splash_update(Slot80 *p)
{
    return RunPart(p);
}

int besaid_wakka_splash_close(Slot80 *p)
{
    effect_debug_log(g_msg_splash_close, g_effect_frame);
    return FreePart(p);
}

int besaid_wakka_effect_init(int effectId)
{
    effect_debug_log(g_msg_effect_init);
    SetupSceneParticles(effectId);
    timed_effect_ring_init(&g_tt_scene, g_effect_timeline, 2);
    g_wakka_chr = AtelGetCharHandleFromBindPC2(4);
    if (g_wakka_chr == 0) {
        effect_debug_error(g_msg_pc_wakka);
    }
    g_tidus_chr = AtelGetCharHandleFromBindPC2(0);
    if (g_tidus_chr == 0) {
        effect_debug_error(g_msg_pc_tidus);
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

int besaid_wakka_effect_update(void)
{
    if (g_motion_ready == 0) {
        return 0;
    }
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    MsCopyScreenMatrix(g_pppScreenMatrix);
    MsCopyCameraMatrix(g_pppCameraMatrix);
    g_pppPacketPtr = g_ppp_packet_buf;
    if (AtelGetEffectFlag(0) != 0) {
        effect_debug_screen_locate(0x20, 0x1A);
        effect_debug_screen_print(g_msg_time, g_tt_scene.frame);
        if (timed_effect_ring_update(&g_tt_scene) == 0) {
            effect_debug_log(g_msg_effect_terminate_time, g_effect_frame);
            MsEffectTerminate(g_effect_id);
            return 1;
        }
    }
    g_effect_frame = g_effect_frame + 1;
    return 1;
}

int effect_callback3c_stub(void)
{
    return 1;
}

int effect_optional_callbacks_stub(void)
{
    return 1;
}

#include "effect_debug_output.inc.c"

void func_01B00E70(void)
{
}

void func_01B00E78(void)
{
}

void effect_debug_screen_locate(int a, int b)
{
}

#include "timed_effect_ring_debug_init.inc.c"
