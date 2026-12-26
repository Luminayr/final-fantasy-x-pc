/* Effect 09493 (Energy Rain, underwater): one frame in which the caster swims backwards. He moves along a curve and
 * turns towards the targets; after 10 frames the ball of energy starts to gather. At the end the script goes on. */
#include "effect_script.h"
#include "common.h"
#include "vector_ops.h"
#include "scene.h"
#include "p8_math.h"

extern void energy_rain_charge_orb_start(void);

void energy_rain_uw_swim_back_step(EffectScript *script)
{
    EnergyRainWork *work = g_scene_work;
    float t;
    int i;

    if (work->swimFrames > 0) {
        work->swimFrames--;
    }
    t = (float)work->swimFrames / (float)work->swimDuration;
    for (i = 0; i < 3; i++) {
        float delta = work->swimPosition.f[i] - work->origin.f[i];
        work->casterPosition.f[i] = work->origin.f[i] + curve_blend_5pt(delta, delta * 0.99f, delta * 1.1f, delta * 0.8f, 0.0f, t);
    }
    work->casterRotation[1] = wrapped_angle(angle_unwrap_signed(work->casterRotation[1], work->returnRotation.f[1]) * (1.0f - t) +
                                            work->casterRotation[1] * t);
    effect_target_make_scale_rot_mtx(-1, &work->casterMatrix, work->casterRotation);
    if (work->swimFrames == 50) {
        energy_rain_charge_orb_start();
    }
    if (work->swimFrames <= 0) {
        copy_vec(&work->casterPosition, &work->swimPosition);
        script->state = EFFECT_SCRIPT_RUNNING;
    }
}
