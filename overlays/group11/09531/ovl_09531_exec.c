/* Effect 09531: one frame. It keeps the last ten places of the ball. Effect flag 0 runs the timeline of the heading,
 * flag 1 the one of the splash, and flag 2 ends the effect. */
#include "timed_effect.h"
#include "particle_runtime.h"

#include "ovl_resident.h"
#include "ovl_globals.h"
#include "externs.h"
#include "p8_api.h"
extern int g_motion_ready;
extern HeapMgr g_particle_heap_mgr;
extern Vec4 g_ball_pos_history[];
extern TtRing g_s1_tt_scene;
extern TtRing g_s0_tt_scene;
extern char g_msg_s0_time[];
extern char g_msg_s1_time[];
extern char g_msg_effect_terminate[];

extern u8 *g_pppPacketPtr;

struct Chr;

int besaid_swim_update(void)
{
    int i;
    if (g_motion_ready == 0) {
        return 0;
    }
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    MsCopyScreenMatrix(g_pppScreenMatrix);
    MsCopyCameraMatrix(g_pppCameraMatrix);
    g_pppPacketPtr = g_ppp_packet_buf;
    for (i = 8; i >= 0; i--) {
        g_ball_pos_history[i + 1].x = g_ball_pos_history[i].x;
        g_ball_pos_history[i + 1].y = g_ball_pos_history[i].y;
        g_ball_pos_history[i + 1].z = g_ball_pos_history[i].z;
    }
    Ch_ElemGetPos(g_ball_chr, 0, 0, g_ball_pos_history);
    if (AtelGetEffectFlag(0) != 0) {
        effect_debug_screen_locate(0x20, 0x1A);
        effect_debug_screen_print(g_msg_s0_time, g_s0_tt_scene.frame);
        timed_effect_ring_update(&g_s0_tt_scene);
    }
    if (AtelGetEffectFlag(1) != 0) {
        effect_debug_screen_locate(0x20, 0x1B);
        effect_debug_screen_print(g_msg_s1_time, g_s1_tt_scene.frame);
        timed_effect_ring_update(&g_s1_tt_scene);
    }
    if (AtelGetEffectFlag(2) != 0) {
        timed_effect_ring_end_quiet(&g_s0_tt_scene);
        timed_effect_ring_end_quiet(&g_s1_tt_scene);
        effect_debug_log(g_msg_effect_terminate);
        MsEffectTerminate(g_effect_id);
        return 1;
    }
    g_effect_frame++;
    return 1;
}
