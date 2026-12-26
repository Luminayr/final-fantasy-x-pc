/* Macalania Spring: one frame of a wake at Yuna on the water. It lies at the place of her bone 6, at the height
 * SHARED_S1, along the level part of the bone's second axis. Returns 0 when the part has ended. Shared by two
 * functions of 09710: the includer defines SHARED_FN and SHARED_S1 and declares the types and externs. */
int SHARED_FN(Slot80 *slot)
{
    float surface[4][4];
    float bone[4][4];
    float scale[4][4];
    float direction[4];

    chr_get_elem_mtx_normalized(g_yuna_chr, 6, bone);
    sceVu0CopyVector(direction, bone[1]);
    direction[1] = 0.0f;
    sceVu0ScaleVectorXYZ(direction, direction, 1.0f);
    mtx_look_dir(surface, direction);
    sceVu0CopyVector(surface[3], bone[3]);
    surface[3][1] = SHARED_S1;
    effect_debug_draw_matrix_axes(surface, 20.0f);
    mtx_make_scale_uniform(scale, slot->pose.scale[0]);
    sceVu0MulMatrix(surface, surface, scale);
    sceVu0CopyMatrix(&g_pppWorldMatrix, surface);
    sceVu0MulMatrix(&g_pppWorldViewMatrix, &g_pppCameraMatrix, &g_pppWorldMatrix);
    sceVu0MulMatrix(&g_pppWorldScreenMatrix, &g_pppScreenMatrix, &g_pppWorldViewMatrix);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    return _pppRunPart(slot, PARTICLE_STEP_CALLBACKS) == 0;
}
