/* One frame of an effect that belongs to an event. Flag 0 of the event script runs the ring of timed effects and
 * shows the frame on the debug screen, flag 1 ends the effect. The includer defines SHARED_FN and SHARED_S1 to SHARED_S13, and
 * declares what is used here. */
int SHARED_FN(void)
{
    if (SHARED_S1 == 0) {
        return 0;
    }
    g_PppCurrentHeapMgr = &SHARED_S2;
    MsCopyScreenMatrix(g_pppScreenMatrix);
    MsCopyCameraMatrix(g_pppCameraMatrix);
    g_pppPacketPtr = SHARED_S3;
    if (AtelGetEffectFlag(0) != 0) {
        SHARED_S4(0x20, 0x1A);
        SHARED_S5(SHARED_S6, SHARED_S7.frame);
        SHARED_S8(&SHARED_S7);
    }
    if (AtelGetEffectFlag(1) != 0) {
        SHARED_S9(&SHARED_S7);
        SHARED_S10(SHARED_S11, SHARED_S12);
        MsEffectTerminate(SHARED_S13);
        return 1;
    }
    SHARED_S12 = SHARED_S12 + 1;
    return 1;
}
