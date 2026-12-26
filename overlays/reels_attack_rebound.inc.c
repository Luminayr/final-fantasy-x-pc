/* The ball bounces off the target, falls and bounces on the ground until it has faded. The including file defines
 *   REELS_REBOUND_TASK   the function
 *   REELS_FRAME_RUNS     1, or the test that the scene is not paused
 * The includer declares what is used here. */
#include "p8_math.h"
void REELS_REBOUND_TASK(P8Task *task) {
    float t;
    EffectVec prev;
    TrailFlight *obj;
    ReelsScene *scene;
    BounceGroup *group;
    float floorY;
    s32 alpha;

    obj = task->arg.work;
    scene = g_scene;
    group = &scene->bounce;

    if (obj->remaining > 0 && REELS_FRAME_RUNS) {
        obj->remaining--;
    }

    MMI_COPY_VEC_A3(&prev, obj->start);

    obj->velocity[1] += 0.4f;
    VU0_ADD_XYZ_INPLACE(obj->start, obj->velocity);
    floorY = scene->origin.v.y - 2.0f;
    if (obj->start[1] >= floorY) {
        float len;

        obj->end[1] = obj->velocity[1] * -0.75f;
        obj->end[0] = obj->velocity[0] * 0.95f;
        obj->end[2] = obj->velocity[2] * 0.95f;
        if (obj->end[1] > 0.0f) {
            obj->end[1] = 0.0f;
        }
        if (obj->direction[0] < 0.0f) {
            if (obj->end[0] < 0.0f) {
                obj->end[0] = 0.0f;
            }
        } else {
            if (obj->end[0] >= 0.0f) {
                obj->end[0] = 0.0f;
            }
        }
        if (obj->direction[2] < 0.0f) {
            if (obj->end[2] < 0.0f) {
                obj->end[2] = 0.0f;
            }
        } else {
            if (obj->end[2] >= 0.0f) {
                obj->end[2] = 0.0f;
            }
        }

        MMI_COPY_VEC_A3(obj->velocity, obj->end);

        if (obj->end[1] > 0.0f) {
            t = obj->start[1] - floorY;
            t /= obj->start[1] - prev.y;
            obj->start[0] = prev.x + (obj->start[0] - prev.x) * t;
            obj->start[2] = prev.z + (obj->start[2] - prev.z) * t;
        }
        obj->start[1] = floorY;

        VU0_LENGTH_XYZ_A3(len, obj->velocity);

        t = len / obj->end[3];
        obj->angularVelocity[0] *= t;
        obj->angularVelocity[1] *= t;
    }

    wrap_angle(&obj->angles[0], obj->angularVelocity[0]);
    wrap_angle(&obj->angles[1], obj->angularVelocity[2]);

    alpha = 0x80;
    if (obj->remaining < 20) {
        alpha = fade_level(0x80, 0, obj->remaining, 20);
    }
    blitz_weapon_draw_mdc(obj->angles, obj->start, alpha);

    if (obj->remaining <= 0) {
        group->completed++;
        effect_task_free(task);
    }
}
