/* One frame of the ring of timed effects. The particles stand still while the game does; the effect ends with the
 * last entry of the ring. The includer defines SHARED_FN and SHARED_S1 to SHARED_S4, and declares what is used here. */
int SHARED_FN(void)
{
    if (g_motion_ready == 0) {
        return 0;
    }
    g_pppUpdatePaused = 0;
    if (Sg_GetCurExecFrames() == 0) {
        g_pppUpdatePaused = 1;
    }
    g_PppCurrentHeapMgr = SHARED_S1;
    MsCopyScreenMatrix(g_pppScreenMatrix);
    MsCopyCameraMatrix(g_pppCameraMatrix);
    g_pppPacketPtr = g_ppp_packet_buf;
    if (SHARED_S2(SHARED_S3) == 0) {
        MsEffectTerminate(g_effect_id);
        return 1;
    }
    SHARED_S4++;
    return 1;
}
