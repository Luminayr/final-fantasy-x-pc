#include "common.h"

#include "p8_math.h"
#include "scene.h"

void blitz_ace_uw_ascend_start(void)
{
    float offset[4];
    BlitzAceWork *work = g_scene_work;

    copy_vec(&work->pathStart, &work->casterPosition);
    copy_vec(&work->pathEnd, &work->casterPosition);
    work->casterRotation.f[0] = PI * -0.45f;
    offset[0] = 0.0f;
    offset[1] = -50.0f;
    offset[2] = 0.0f;
    offset[3] = 1.0f;
    vec3_add_rotated_offset(&work->casterRotation, &work->pathEnd, offset);
    effect_target_make_scale_rot_mtx(-1, &work->casterMatrix, &work->casterRotation);
    work->pathFrames = 30;
}
