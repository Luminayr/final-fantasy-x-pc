#include "common.h"

#include "vector_ops.h"
#include "scene.h"

void blitz_ace_dash_start(void)
{
    BlitzAceWork *work = g_scene_work;
    P8PObj *dash = &work->particles[10];

    particle_mgr_start(&g_particle_mgr, dash, BLITZ_ACE_PARTICLE_DASH, 0.015f, 0, 0, 0);
    copy_vec(&work->particles[10].trans, &work->origin);
    dash->rot.f[1] = work->yaw;
    dash->trans.f[1] -= 0.5f;
    work->casterRotation.f[0] = 0.0f;
    work->casterRotation.f[1] = work->yaw;
    work->casterRotation.f[2] = 0.0f;
    work->casterRotation.f[3] = 0.0f;
    effect_target_make_scale_rot_mtx(-1, &work->casterMatrix, &work->casterRotation);
    copy_vec(&work->casterMatrix.r[3], &work->origin);
    copy_vec(&work->casterPosition, &work->origin);
    effect_target_set_org_mtx(-1, &work->casterMatrix);
    effect_screen_fade_gray_start(&work->fades[0], 1.0f, 0.5f, 30, 0);
}
