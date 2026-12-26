/* Effect 09436 (Energy Rain): the way of the caster to the targets, three functions for the effect script. The first
 * turns on the afterimage of the weapon. The second starts a particle at the caster and puts the caster under the
 * control of the scene. The third moves the caster along a straight line, frame by frame; 8 frames before the end the
 * motion of the vault begins. */
#include "vector_ops.h"
#include "p8_motion.h"
#include "effect_script.h"
#include "common.h"
#include "scene.h"
#include "ovl_resident.h"

extern P8Motion g_caster_motion_seq;
extern const P8MotCmd g_vault_motion_cmds[];

struct Chr;

void energy_rain_afterimage_start(void)
{
    EnergyRainWork *work = g_scene_work;

    work->afterimage = op_et_weapon_afterimage(effect_target_get_handle(-1), 0, 0, 0, 0, 0, 0);
}

void energy_rain_dash_start(void)
{
    EnergyRainWork *work = g_scene_work;
    P8PObj *dash = &work->particles[7];
    P8Vec *origin = &work->origin;
    P8Mtx *matrix;

    particle_mgr_start(&g_particle_mgr, dash, ENERGY_RAIN_PARTICLE_DASH, 0.15f, 0, 0, 0);
    copy_vec(&work->particles[7].trans, origin);
    matrix = &work->casterMatrix;
    dash->rot.f[1] = work->yaw;
    dash->trans.f[1] -= 0.5f;
    work->casterRotation.f[0] = 0.0f;
    work->casterRotation.f[1] = work->yaw;
    work->casterRotation.f[2] = 0.0f;
    work->casterRotation.f[3] = 0.0f;
    effect_target_make_scale_rot_mtx(-1, matrix, &work->casterRotation);
    copy_vec(&work->casterMatrix.r[3], origin);
    copy_vec(&work->casterPosition, origin);
    effect_target_set_org_mtx(-1, matrix);
}

void energy_rain_approach_step(EffectScript *script)
{
    EnergyRainWork *work = g_scene_work;
    float left;
    float done;

    if (work->approachFrames > 0) {
        work->approachFrames -= 1;
    }
    left = (float)work->approachFrames / (float)work->approachDuration;
    done = 1.0f - left;
    work->casterPosition.f[0] = work->approachEnd.f[0] * done + work->origin.f[0] * left;
    work->casterPosition.f[2] = work->approachEnd.f[2] * done + work->origin.f[2] * left;
    if (work->approachFrames == 8) {
        effect_motion_seq_init(-1, &g_caster_motion_seq, g_vault_motion_cmds);
    }
    if (work->approachFrames <= 0) {
        script->state = EFFECT_SCRIPT_RUNNING;
    }
}
