/* The middle of the targets that the effect hits, reckoned from a start position. The includer defines
 * START_POS, the start position. */
static __inline__ void calc_center(float *dst)
{
    float pos[4];
    float sum[4];
    float origin[4];
    s32 i;
    s32 n = 0;

    sceVu0CopyVector(origin, START_POS);
    sum[0] = 0.0f;
    sum[1] = 0.0f;
    sum[2] = 0.0f;
    sum[3] = 1.0f;
    for (i = 0; i < g_target_count; i++) {
        if (MsEffectGetTargetFlag(g_target_ids[i])) {
            MsGetChrBtlPos(g_target_ids[i], pos);
            OVL_VEC3_SUB(pos, pos, origin);
            OVL_VEC3_ADD(sum, sum, pos);
            n++;
        }
    }
    VU0_KE_SCALE_XYZ(pos, sum, 1.0f / n);
    OVL_VEC3_ADD(dst, origin, pos);
    dst[3] = 1.0f;
}
