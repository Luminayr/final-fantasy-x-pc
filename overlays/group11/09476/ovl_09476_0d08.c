/* Effect 09476 (Wakizashi): the start values: place and direction of the caster, and whether there is more than one
 * target. */
#include "wakizashi.h"
#include "p8_api.h"

extern P8Targets g_targets;
extern int g_caster_motion_seq_done;

void wakizashi_init_state(void)
{
    float casterPos[4];
    float targetPos[4];
    float angles[4];
    int multipleTargets;
    WakizashiScene *scene;

    if (g_targets.count == 1) {
        multipleTargets = 0;
    } else {
        multipleTargets = 1;
    }
    scene = g_scene;

    effect_target_get_pos(-1, casterPos, 0);
    effect_target_get_pos(0, targetPos, 0);
    vec3_dir_to_pitch_yaw(angles, casterPos, targetPos);
    effect_target_get_pos(-1, scene->casterPosition.f, 0);
    scene->casterYaw = effect_target_get_yaw(-1);
    scene->multipleTargets = multipleTargets;
    scene->scriptDone = 0;
    g_caster_motion_seq_done = 1;
}
