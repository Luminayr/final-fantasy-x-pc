/* Effect 09494 (Blitz Ace, underwater): the start of the attack. The afterimage of the weapon is turned on and off
 * here. The dash starts a particle at the caster, puts the caster under the control of the scene and lowers the light
 * to half in 30 frames; then the caster is put 35 units and the width of the target away from the first target. */
#include "common.h"

#include "vector_ops.h"
#include "ovl_resident.h"
#include "scene.h"

void blitz_ace_afterimage_start(void)
{
    BlitzAceWork *work = g_scene_work;
    work->afterimage = op_et_weapon_afterimage(effect_target_get_handle(-1), 0, 0, 0, 0, 0, 0);
}

void blitz_ace_afterimage_fade(void)
{
    BlitzAceWork *work = g_scene_work;
    op_et_weapon_afterimage_fade(work->afterimage);
    work->afterimage = -1;
}

void blitz_ace_uw_dash_start(void)
{
    BlitzAceWork *work = g_scene_work;
    P8PObj *dash = &work->particles[2];

    particle_mgr_start(&g_particle_mgr, dash, BLITZ_ACE_PARTICLE_DASH_UNDERWATER, 0.015f, 0, 0, 0);
    copy_vec(&dash->trans, &work->origin);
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

void blitz_ace_uw_approach_target(void)
{
    BlitzAceWork *work = g_scene_work;
    float rotation[4];
    float offset[4];

    rotation[0] = 0.0f;
    rotation[1] = work->yaw;
    rotation[2] = 0.0f;
    offset[0] = 0.0f;
    offset[1] = 0.0f;
    offset[2] = effect_target_get_width(0) + 35.0f;
    effect_target_get_pos(0, &work->approach, 0);
    vec3_add_rotated_offset(rotation, &work->approach, offset);
    copy_vec(&work->casterPosition, &work->approach);
}
