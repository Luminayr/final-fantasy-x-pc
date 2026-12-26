/* Effect 09494 (Blitz Ace, underwater): the shot. The ball starts 80 units in front of the target, 25 above the
 * caster's height, with a trail behind it, and flies for 12 frames to the body of the target. */
#include "common.h"

#include "vector_ops.h"
#include "scene.h"

extern void blitz_ace_ball_trail_track(P8PObj *);

void blitz_ace_ball_shot_init(void)
{
    float position[4];
    float rotation[4];
    float offset[4];
    BlitzAceWork *work = g_scene_work;
    P8PObj *trail;

    particle_mgr_free(&g_particle_mgr, &work->particles[5]);
    effect_target_get_pos(0, position, 4);
    copy_vec(&work->pathEnd, position);
    position[1] = work->casterPosition.f[1];
    rotation[0] = 0.0f;
    rotation[1] = work->yaw;
    rotation[2] = 0.0f;
    rotation[3] = 0.0f;
    offset[0] = 0.0f;
    offset[1] = -25.0f;
    offset[2] = 80.0f;
    offset[3] = 1.0f;
    vec3_add_rotated_offset(rotation, position, offset);
    copy_vec(&work->pathStart, position);
    work->ballRotation.f[0] = 0.0f;
    work->ballRotation.f[1] = work->yaw;
    work->ballRotation.f[2] = 0.0f;
    work->ballRotation.f[3] = 0.0f;
    effect_target_make_scale_rot_mtx(1, &work->ballMatrix, &work->ballRotation);
    copy_vec(&work->ballMatrix.r[3], position);
    copy_vec(&work->ballPosition, position);
    effect_target_set_org_mtx(1, &work->ballMatrix);
    trail = &work->particles[1];
    particle_mgr_start(&g_particle_mgr, trail, BLITZ_ACE_PARTICLE_BALL_TRAIL, 0.04f, 0, 0, 0);
    vec3_dir_to_pitch_yaw(rotation, &work->pathStart, &work->pathEnd);
    trail->rot.f[0] = rotation[0];
    trail->rot.f[1] = rotation[1];
    trail->on_tick = blitz_ace_ball_trail_track;
    copy_vec(&work->shotRotation, rotation);
    work->pathFrames = 12;
    work->sparkDelay = 1;
}
