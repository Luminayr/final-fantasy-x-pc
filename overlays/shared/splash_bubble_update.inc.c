/* The bubble at the head of Tidus. The includer defines SPLASH_BUBBLE_UPDATE and declares what is used here. */
int SPLASH_BUBBLE_UPDATE(void)
{
    Ch_ElemGetPos(g_tidus_chr, 0x66, 0, &g_bubble_pos);
    g_bubble_pos.y -= 0.2f;
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    MsCopyScreenMatrix(g_pppScreenMatrix);
    MsCopyCameraMatrix(g_pppCameraMatrix);
    g_bubble_part.pose.position.x = g_bubble_pos.x;
    g_bubble_part.pose.position.y = g_bubble_pos.y;
    g_bubble_part.pose.position.z = g_bubble_pos.z;
    RunPart(&g_bubble_part);
    return 1;
}
