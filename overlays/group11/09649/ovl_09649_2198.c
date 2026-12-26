/* Overlay 09649: Hellfire (short), puts the targets into the air at once, 125 to 135 units above their places, the
 * farthest at most 35 from the center. */
#include "model_particle_scene.h"
#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"

extern ParticleScene9649 *g_scene_work;
extern ParticleObjectConfig g_targets;
extern void hellfire_targets_lift_task(P8Task *);

void hellfire_targets_lift_start(void) {
    float position[4];
    float angles[4];
    ParticleScene9649 *scene = g_scene_work;
    ParticleTarget *target = scene->targets;
    s32 count = g_targets.count;
    float maxDistance = 0.0f;
    s32 i;
    P8Task *task;

    for (i = 0; i < count; i++) {
        float distance;

        target->motion.done = 1;
        effect_target_get_pos(i, position, 0);
        effect_target_get_ground_y(i);
        target->position[1] = position[1];
        op_random(5.0f);
        /* 125 to 135 units above its place */
        target->position[1] = op_random(5.0f) + -130.0f + position[1];
        position[1] = scene->ground[1];
        distance = vec3_distance(position, scene->ground);
        if (maxDistance < distance) {
            maxDistance = distance;
        }
        target->startRadius = distance;
        target->endRadius = distance;
        vec3_dir_to_pitch_yaw(angles, scene->ground, position);

        target->angle = angles[1];
        target->velocity[0] = 0;
        target->velocity[1] = 0;
        target->velocity[2] = 0;
        target->velocity[3] = 0;
        target->acceleration[0] = 0;
        target->acceleration[1] = 0;
        target->acceleration[2] = 0;
        target->acceleration[3] = 0;
        target->rotation[0] = 0;
        target->angularVelocity = 0.034906585f;

        {
            target->rotation[1] = effect_target_get_yaw(i);
            target->rotation[2] = 0;
            target->rotation[3] = 0;
            target->scale[0] = 0.75f;
            target->scale[1] = 0.75f;
            target->scale[2] = 0.75f;
            target->remaining = 0;
            target->delay = 0;
            target->slowRotation = 1;
            target->mode = 1;
            target->finished = 0;
            effect_target_set_org_mtx(i, target->matrix);
        }

        target++;
        effect_target_play_foot_se(i, 0);
    }

    if (35.0f < maxDistance) {
        target = scene->targets;
        maxDistance = 35.0f / maxDistance;
        for (i = 0; i < g_targets.count; i++) {
            target->endRadius *= maxDistance;
            target++;
        }
    }

    task = effect_task_alloc(hellfire_targets_lift_task);
    effect_task_enqueue(task);
    scene->targetTask = task;
}
