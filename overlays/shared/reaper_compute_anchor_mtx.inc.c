/* Shared: the place of the reaper, in front of the caster: g_reaper_anchor_back_dist is added to the thickness of the
 * caster and goes along his -z, the way he looks. */
#include "common.h"

#include "ovl_resident.h"
extern struct Chr *g_reaper_chr;
extern float g_reaper_anchor_back_dist;
extern float g_reaper_anchor_offset_y;
extern void *g_reaper_mdc;
extern float g_reaper_anchor_pos[4];

struct Chr;
extern float Ch_GetThicknessBtl(struct Chr *chr);
void mtx_normalize_3x3(float *m);

void reaper_reset_calc_norm(void)
{
    Ch_SetCalcNorm(g_reaper_chr, 0);
    g_reaper_mdc = 0;
}

void reaper_compute_anchor_mtx(float (*out)[4], struct Chr *chr)
{
    float mat[4][4];
    float v[4];
    float d;

    Ch_GetRootGlobalMatrix(chr, mat);
    mtx_normalize_3x3(mat[0]);
    d = Ch_GetThicknessBtl(chr);
    sceVu0ScaleVectorXYZ(v, mat[2], -(d + g_reaper_anchor_back_dist));
    sceVu0AddVector(mat[3], mat[3], v);
    mat[3][1] += g_reaper_anchor_offset_y;
    sceVu0CopyMatrix(out, mat);
    sceVu0CopyVector(g_reaper_anchor_pos, out[3]);
}
