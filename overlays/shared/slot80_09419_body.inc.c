/* Body of the update functions of two particles of 09419: the parameter is p. Returns 0 when the part has ended or
 * flag 1 of the scene is set. */
    pppSetMatrix(p);
    sceVu0MulMatrix(&g_pppWorldViewMatrix, &g_pppCameraMatrix, &g_pppWorldMatrix);
    sceVu0MulMatrix(&g_pppWorldScreenMatrix, &g_pppScreenMatrix, &g_pppWorldViewMatrix);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    if (_pppRunPart(p, PARTICLE_STEP_CALLBACKS) != 0) {
        return 0;
    }
    return AtelGetEffectFlag(1) == 0;
