/* Macalania Spring: one frame of a ripple on the water, round Yuna for the first slot of SHARED_S1, else round Tidus.
 * Shared by two functions of 09710: the includer defines SHARED_FN and SHARED_S1, the slots, and declares the types
 * and externs. */
int SHARED_FN(Slot80 *slot)
{
    float surface[4][4];

    if (slot - SHARED_S1 == 0) {
        lake_build_surface_mtx_bone3(surface, g_yuna_chr, g_yuna_ripple_y, slot->pose.scale[0]);
    } else {
        lake_build_surface_mtx_bone3(surface, g_tidus_chr, g_tidus_ripple_y, slot->pose.scale[0]);
    }
    sceVu0CopyMatrix(&g_pppWorldMatrix, surface);
    sceVu0MulMatrix(&g_pppWorldViewMatrix, &g_pppCameraMatrix, &g_pppWorldMatrix);
    sceVu0MulMatrix(&g_pppWorldScreenMatrix, &g_pppScreenMatrix, &g_pppWorldViewMatrix);
    return RunLoopingPart(slot, SPRING_PARTICLE_RIPPLE);
}
