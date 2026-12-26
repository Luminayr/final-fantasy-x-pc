/* Effect 09494 (Blitz Ace, underwater): the ball comes in. It starts 100 units away from the caster, diagonally in
 * front of him and 20 lower, and has 45 frames to a point 20 units above him and 10 beyond him. */
#include "common.h"

#include "vector_ops.h"
#include "scene.h"
#include "p8_math.h"

void blitz_ace_ball_toss_init(void)
{
    float position[4];
    float rotation[4];
    float offset[4];
    BlitzAceWork *work = g_scene_work;

    copy_vec(position, &work->origin);
    rotation[0] = 0.0f;
    rotation[1] = wrapped_angle(work->yaw + 2.3561945f);
    rotation[2] = 0.0f;
    rotation[3] = 0.0f;
    offset[0] = 0.0f;
    offset[1] = 20.0f;
    offset[2] = 100.0f;
    offset[3] = 1.0f;
    vec3_add_rotated_offset(rotation, position, offset);
    copy_vec(&work->pathStart, position);
    copy_vec(&work->pathEnd, &work->origin);
    offset[0] = 0.0f;
    offset[1] = -20.0f;
    offset[2] = -10.0f;
    offset[3] = 1.0f;
    vec3_add_rotated_offset(rotation, &work->pathEnd, offset);
    work->pathFrames = 45;
    work->ballRotation.f[0] = 0.0f;
    work->ballRotation.f[1] = rotation[1];
    work->ballRotation.f[2] = 0.0f;
    work->ballRotation.f[3] = 0.0f;
    effect_target_make_scale_rot_mtx(1, &work->ballMatrix, &work->ballRotation);
    copy_vec(&work->ballMatrix.r[3], position);
    copy_vec(&work->ballPosition, position);
    effect_target_set_org_mtx(1, &work->ballMatrix);
}
