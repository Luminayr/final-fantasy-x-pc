#include "common.h"
#include "vector_ops.h"
#include "externs.h"
#include "scene.h"

extern P8SeqCmd g_launch_sound_cmds[];

void energy_rain_uw_launch_start(void)
{
    EnergyRainWork *work = g_scene_work;
    P8PObj *launch = &work->particles[8];

    particle_mgr_start(&g_particle_mgr, launch, ENERGY_RAIN_PARTICLE_LAUNCH, 0.15f, 0, 0, 0);
    copy_vec(&launch->trans, &work->origin);
    launch->rot.f[1] = work->yaw;
    launch->trans.f[1] -= 2.0f;
    effect_sound_seq_init(&work->sounds[0], &g_effect_oef2_data, g_launch_sound_cmds);
    launch->attachment = &work->sounds[0];
    work->casterRotation[0] = 0.0f;
    work->casterRotation[1] = work->yaw;
    work->casterRotation[2] = 0.0f;
    work->casterRotation[3] = 0.0f;
    effect_target_make_scale_rot_mtx(-1, &work->casterMatrix, work->casterRotation);
    copy_vec(&work->casterMatrix.r[3], &work->origin);
    copy_vec(&work->casterPosition, &work->origin);
    effect_target_set_org_mtx(-1, &work->casterMatrix);
}
