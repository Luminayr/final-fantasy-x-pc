/* One frame of the light on a ripple of the lake. The first part lies on the water at one character, any other at the
 * second. The includer declares Slot80 and defines FIRST_CHR and FIRST_WATER_Y, the first character and the height of
 * the water there, and SECOND_CHR and SECOND_WATER_Y, the same for the second character. */
int lake_ripple_light_update(Slot80 *slot)
{
    float surface[4][4];

    if (slot - g_ripple_light_parts == 0) {
        lake_build_surface_mtx_bone3(surface, FIRST_CHR, FIRST_WATER_Y, slot->pose.scale[0]);
    } else {
        lake_build_surface_mtx_bone3(surface, SECOND_CHR, SECOND_WATER_Y, slot->pose.scale[0]);
    }
    sceVu0CopyMatrix(&g_pppWorldMatrix, surface);
    sceVu0MulMatrix(&g_pppWorldViewMatrix, &g_pppCameraMatrix, &g_pppWorldMatrix);
    sceVu0MulMatrix(&g_pppWorldScreenMatrix, &g_pppScreenMatrix, &g_pppWorldViewMatrix);
    return RunLoopingPart(slot, SPRING_PARTICLE_RIPPLE_LIGHT);
}
