#include "group11/09734/sys_motion_seq.h"
#include "common.h"

#include "ovl_resident.h"
#include "p8_api.h"
#include "looping_particle.h"
extern struct Chr *g_reaper_chr;
extern SysMotionEntry g_reaper_motion_cmds[];
extern float g_reaper_scale;
extern float g_reaper_anchor_rot[4];
extern float g_reaper_anchor_scale[4];
extern float g_reaper_anchor_mtx[4][4];
extern int g_reaper_fade_done;
extern SysMotionSeq g_reaper_motion_seq;
extern float g_reaper_org_mtx[16];

struct Chr;

int particle_free_pobject_done(Slot80 *part)
{
    return FreePart(part);
}

#include "shared/reaper_chr_init.inc.c"

int farplane_wind_chr_update(void)
{
    float mat[4][4];

    mtx_make_scale_uniform(mat, g_reaper_scale * 0.00100000005f);
    sceVu0MulMatrix(g_reaper_org_mtx, g_reaper_anchor_mtx, mat);
    Ch_SetOrgMatrix(g_reaper_chr, g_reaper_org_mtx);
    effect_sys_motion_seq_update(&g_reaper_motion_seq);
    return g_reaper_fade_done == 0;
}
