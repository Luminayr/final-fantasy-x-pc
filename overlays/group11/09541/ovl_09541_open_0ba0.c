/* Effect 09541: one frame. Effect flag 0 of the event script runs the timeline, flag 1 ends the effect. */
#include "common.h"

#include "ovl_resident.h"
#include "ovl_globals.h"
#include "externs.h"
#include "p8_api.h"
extern struct HeapMgr *g_PppCurrentHeapMgr;
extern u8 *g_pppPacketPtr;
extern u8 *g_ppp_packet_buf;
extern int g_effect_id;
extern struct HeapMgr g_particle_heap_mgr;
extern char g_msg_effect_terminate_time[];

int bevelle_transform_update(void)
{
    if (g_motion_ready == 0) {
        return 0;
    }
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    MsCopyScreenMatrix(g_pppScreenMatrix);
    MsCopyCameraMatrix(g_pppCameraMatrix);
    g_pppPacketPtr = g_ppp_packet_buf;
    if (AtelGetEffectFlag(0) != 0) {
        timed_effect_ring_update(&g_tt_scene);
    }
    if (AtelGetEffectFlag(1) != 0) {
        timed_effect_ring_end(&g_tt_scene);
        effect_debug_log(g_msg_effect_terminate_time, g_effect_frame);
        MsEffectTerminate(g_effect_id);
        return 1;
    }
    g_effect_frame++;
    return 1;
}
