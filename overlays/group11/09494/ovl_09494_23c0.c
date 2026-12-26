/* Effect 09494 (Blitz Ace, underwater): moves the caster along his way in 30 frames, and puts him back upright at
 * his place. */
#include "common.h"

#include "p8_math.h"
#include "scene.h"

void blitz_ace_uw_ascend_update(void)
{
    BlitzAceWork *work = g_scene_work;
    float t;

    if (work->pathFrames > 0) {
        work->pathFrames--;
        t = (float)work->pathFrames / 30.0f;
    } else {
        t = 1.0f;
    }
    lerp_vec(&work->casterPosition, work->pathStart.f, work->pathEnd.f, t);
}

void blitz_ace_uw_reset_pose(void)
{
    BlitzAceWork *work = g_scene_work;

    work->casterRotation.f[0] = 0.0f;
    effect_target_make_scale_rot_mtx(-1, &work->casterMatrix, &work->casterRotation);
    copy_vec(&work->casterPosition, &work->origin);
}
