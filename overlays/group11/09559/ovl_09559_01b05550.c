/* Effect 09559 (Delta Attack): places the targets on a circle. In one battle they keep their places round the first
 * target instead. */
#include "scene_objects.h"

extern int g_is_battle_395_70;
void scene_actors_place_in_circle(SceneActor *, int, float *, u16, u16, float);

void delta_attack_place_targets(SceneActor *targets, int count, float *center, u16 startAngle, u16 yaw, float radius)
{
    int i;
    SceneActor *target;

    /* In this battle the others keep their places round the first target, at half the distance. */
    if (g_is_battle_395_70 != 0) {
        target = targets;
        for (i = 0; i < count; i++, target++) {
            if (i == 0) {
                target->position.pos[0] = center[0];
                target->position.pos[1] = center[1];
                target->position.pos[2] = center[2];
                target->position.pos[3] = 1.0f;
            } else {
                float spread = (targets[0].scale / targets[0].baseScale) * 0.5f;
                target->position.pos[0] = center[0] + (target->battlePos.pos[0] - targets[0].battlePos.pos[0]) * spread;
                target->position.pos[1] = center[1] + (target->battlePos.pos[1] - targets[0].battlePos.pos[1]) * spread;
                target->position.pos[2] = center[2] + (target->battlePos.pos[2] - targets[0].battlePos.pos[2]) * spread;
                target->position.pos[3] = 1.0f;
            }
            target->yaw = yaw;
        }
    } else {
        scene_actors_place_in_circle(targets, count, center, startAngle, yaw, radius);
    }
}
