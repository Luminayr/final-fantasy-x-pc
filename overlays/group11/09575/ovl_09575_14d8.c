#include "ovl_resident.h"
#include "ovl_globals.h"
#include "externs.h"
#include "p8_api.h"

extern int g_motion_ready;
extern u8 *g_ppp_packet_buf;
extern struct HeapMgr g_particle_heap_mgr;
extern int g_effect_frame;

extern u8 *g_pppPacketPtr;


int blaster_update(void)
{
    int running;

    if (g_motion_ready == 0) {
        return 0;
    }
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    MsCopyScreenMatrix(g_pppScreenMatrix);
    MsCopyCameraMatrix(g_pppCameraMatrix);
    g_pppPacketPtr = g_ppp_packet_buf;
    effect_debug_screen_locate(0x20, 0x1A);
    if (g_caster_motion_variant == 0) {
        running = timed_effect_ring_update(&g_motion_177_tt_scene);
    } else {
        running = timed_effect_ring_update(&g_motion_185_tt_scene);
    }
    if (running == 0) {
        if (g_caster_motion_variant == 0) {
            timed_effect_ring_end_quiet(&g_motion_177_tt_scene);
        } else {
            timed_effect_ring_end_quiet(&g_motion_185_tt_scene);
        }
        MsEffectTerminate(g_effect_id);
        return 1;
    }
    g_effect_frame += 1;
    return 1;
}
