/* Effect 09436 (Energy Rain): plans the leap at the target, from the end of the dash to a point at its body, in 9 to
 * 15 frames. */
#include "vu0.h"
#include "scene.h"
#include "vu0_overlay.h"

void energy_rain_plan_vault(void)
{
    EnergyRainWork *work = g_scene_work;
    float *from = work->approachEnd.f;
    float *to = work->vaultEnd.f;
    s32 frames;

    effect_target_get_opt_pos(work->target, 1, to);
    work->vaultEnd.f[1] += 5.0f;
    frames = (s32)(vec3_distance(from, to) * 0.5f);
    if (frames <= 8) {
        frames = 9;
    }
    if (frames >= 16) {
        frames = 15;
    }
    OVL_SUB_XYZ_SRC_FIRST(work->vaultStep.f, to, from);

    OVL_SCALE_XYZ_V1(work->vaultStep.f, work->vaultStep.f, 1.0f / (float)frames);

    work->vaultFrames = frames;
    work->vaultStep.f[3] = 0.0f;
}
