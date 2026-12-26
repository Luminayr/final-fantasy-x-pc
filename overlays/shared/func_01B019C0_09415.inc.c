/* One frame of an effect that belongs to an event and also draws shapes, which have their own packet buffer. Flag 0
 * of the event script runs the ring of timed effects and shows the frame on the debug screen, flag 1 ends the effect.
 * The includer defines SHARED_FN, SHAPE_PACKET_PTR, SHAPE_PACKET_BUF and MSG_FRAME, and declares what is used here. */
int SHARED_FN(void)
{
    if (g_motion_ready == 0) {
        return 0;
    }
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    MsCopyScreenMatrix(&g_pppScreenMatrix);
    MsCopyCameraMatrix(&g_pppCameraMatrix);
    g_pppPacketPtr = g_ppp_packet_buf;
    SHAPE_PACKET_PTR = SHAPE_PACKET_BUF;
    if (AtelGetEffectFlag(0) != 0) {
        effect_debug_screen_locate(0x20, 0x1A);
        effect_debug_screen_print(MSG_FRAME, g_tt_scene);
        timed_effect_ring_update(&g_tt_scene);
    }
    if (AtelGetEffectFlag(1) != 0) {
        timed_effect_ring_end_quiet(&g_tt_scene);
        effect_debug_log(g_msg_effect_terminate);
        MsEffectTerminate(g_effect_id);
        return 1;
    }
    g_effect_frame++;
    return 1;
}
