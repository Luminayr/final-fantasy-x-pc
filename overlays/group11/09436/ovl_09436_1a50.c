/* Effect 09436 (Energy Rain): one frame of the backflip. The caster flies along a curve and turns towards the
 * targets; 10 frames before the end the ball of energy starts to gather. At the end the script goes on. */
#include "effect_script.h"
#include "common.h"
#include "scene.h"
#include "vector_ops.h"
#include "p8_math.h"

extern void energy_rain_charge_orb_start(void);

void energy_rain_backflip_step(EffectScript *script) {
    EnergyRainWork *work = g_scene_work;
    float t;
    s32 i;

    if (work->backflipFrames > 0) {
        work->backflipFrames -= 1;
    }

    t = (float)work->backflipFrames / (float)work->backflipDuration;
    for (i = 0; i < 3; i++) {
        float diff = work->backflipEnd.f[i] - work->vaultEnd.f[i];
        work->casterPosition.f[i] = work->vaultEnd.f[i] + curve_blend_5pt(diff, diff * 1.01f, diff * 1.5f, diff, 0.0f, t);
    }

    work->casterRotation.f[1] = wrapped_angle(angle_unwrap_signed(work->casterRotation.f[1], work->returnRotation.f[1]) * (1.0f - t) +
                                              work->casterRotation.f[1] * t);

    effect_target_make_scale_rot_mtx(-1, &work->casterMatrix, &work->casterRotation);

    if (work->backflipFrames == 10) {
        energy_rain_charge_orb_start();
    }
    if (work->backflipFrames <= 0) {
        copy_vec(&work->casterPosition, &work->backflipEnd);
        script->state = EFFECT_SCRIPT_RUNNING;
    }
}
