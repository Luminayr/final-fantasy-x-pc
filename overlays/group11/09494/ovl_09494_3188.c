/* Effect 09494 (Blitz Ace, underwater): the way back of the caster. The landing puts the caster at the old place at
 * once, and the light comes back after 60 frames. The return takes 60 frames instead: the caster glides from where it
 * is, 80 units up, to the old place and turns on the way; at its end the light comes back. */
#include "common.h"

#include "p8_math.h"
#include "scene.h"

extern float g_return_blend_curve[];
extern float g_return_pitch_curve[];

void blitz_ace_uw_landing_start(void) {
    BlitzAceWork *work = g_scene_work;

    copy_vec(&work->casterPosition, &work->origin);
    effect_screen_fade_gray_start(&work->fades[1], 0.5f, 1.0f, 30, 60);
}

void blitz_ace_uw_return_start(void) {
    BlitzAceWork *work = g_scene_work;

    copy_vec(&work->pathStart, &work->casterPosition);
    work->pathStart.f[1] = work->origin.f[1] - 80.0f;
    wrap_angle(&work->casterRotation.f[0], PI);
    work->returnFrames = 60;
}

void blitz_ace_uw_return_update(void) {
    BlitzAceWork *work = g_scene_work;

    if (work->returnFrames > 0) {
        float blend;
        float pitch;
        work->returnFrames--;
        blend = (float)work->returnFrames / 60.0f;
        blend = float_table_sample_smooth(blend * 8.0f, g_return_blend_curve, 8, 1);
        lerp_vec(&work->casterPosition, work->pathStart.f, work->origin.f, blend);
        pitch = (float)work->returnFrames / 60.0f;
        pitch = angle_table_sample_smooth(pitch * 12.0f, g_return_pitch_curve, 12, 1);
        if (pitch > PI) {
            pitch -= TWO_PI;
        } else if (pitch < -PI) {
            pitch += TWO_PI;
        }
        work->casterRotation.f[0] = pitch;
        effect_target_make_scale_rot_mtx(-1, &work->casterMatrix, &work->casterRotation);
        if (work->returnFrames == 0) {
            effect_screen_fade_gray_start(&work->fades[1], 0.5f, 1.0f, 30, 0);
        }
    }
}
