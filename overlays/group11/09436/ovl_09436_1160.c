/* Effect 09436 (Energy Rain): looks for the target that is closest to the caster, and the direction to it. */
#include "common.h"
#include "scene.h"

void energy_rain_find_closest_target(void) {
    float target_pos[4];
    float caster_pos[4];
    float direction[4];
    EnergyRainWork *work = g_scene_work;
    float best_distance = 10000.0f;
    s32 best_target = 0;
    s32 i;

    for (i = 0; i < g_targets.count; i++) {
        float distance;
        effect_target_get_pos(i, target_pos, 0);
        distance = vec3_distance(&work->origin, target_pos);
        if (distance < best_distance) {
            best_distance = distance;
            best_target = i;
        }
    }

    effect_target_get_pos(-1, caster_pos, 0);
    effect_target_get_pos(best_target, target_pos, 0);
    vec3_dir_to_pitch_yaw(direction, caster_pos, target_pos);
    work->target = best_target;
    work->yaw = direction[1];
}
