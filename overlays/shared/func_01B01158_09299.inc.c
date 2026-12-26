/* One frame of an effect that belongs to an event. Flag 0 of the event script runs the ring of timed effects, flag 1
 * ends the effect. The includer defines SHARED_FN and SHARED_S1 to SHARED_S10, and declares what is used here. */
int SHARED_FN(void)
{
    if (SHARED_S1 == 0) return 0;
    g_PppCurrentHeapMgr = &SHARED_S2;
    MsCopyScreenMatrix(g_pppScreenMatrix);
    MsCopyCameraMatrix(g_pppCameraMatrix);
    g_pppPacketPtr = SHARED_S3;
    if (AtelGetEffectFlag(0) != 0) {
        SHARED_S4(&SHARED_S5);
    }
    if (AtelGetEffectFlag(1) != 0) {
        SHARED_S6(&SHARED_S5);
        SHARED_S7(SHARED_S8, SHARED_S9);
        MsEffectTerminate(SHARED_S10);
        return 1;
    }
    SHARED_S9 = SHARED_S9 + 1;
    return 1;
}
