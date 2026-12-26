/* Blitzoff: one frame of the particle on the ball, which follows the position of the ball. The includer defines
 * SHARED_FN, BALL_PART and BALL_POSITION, and declares what is used here. */
int SHARED_FN(void)
{
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    BindParticleResources(&g_particle_heap_mgr, g_particle_cfg);
    MsCopyScreenMatrix(&g_pppScreenMatrix);
    MsCopyCameraMatrix(&g_pppCameraMatrix);
    BALL_PART.pose.position.x = BALL_POSITION[0];
    BALL_PART.pose.position.y = BALL_POSITION[1];
    BALL_PART.pose.position.z = BALL_POSITION[2];
    pppSetMatrix(&BALL_PART);
    sceVu0MulMatrix(&g_pppWorldViewMatrix, &g_pppCameraMatrix, &g_pppWorldMatrix);
    sceVu0MulMatrix(&g_pppWorldScreenMatrix, &g_pppScreenMatrix, &g_pppWorldViewMatrix);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    _pppRunPart(&BALL_PART, PARTICLE_STEP_CALLBACKS);
    return 1;
}
