/* Overlay 09607: Hellfire, sparks around the origin, and at two bones of the caster while they are near the ground. */
#include "model_particle_scene.h"
#include "animated_particle_slot.h"
#include "vu0.h"

#include "ovl_resident.h"
#include "p8_api.h"
#include "hellfire_particles.h"
extern P8PppMgr g_particle_mgr;
extern ParticleScene9607 *g_scene_work;

static inline void copy_vec(void *dst, void *src)
{
    MMI_COPY_VEC_A3(dst, src);
}

void dark_hellfire_origin_sparks_update(void)
{
    float turn[16];
    float spread[4];
    float radius[4];
    ParticleScene9607 *scene = g_scene_work;
    int i;

    radius[0] = 0.0f;
    radius[1] = 0.0f;
    radius[3] = 1.0f;

    for (i = 0; i < 8; i++) {
        AnimatedParticleSlot *spark = animated_particle_pool_alloc();
        if (spark == 0) {
            break;
        }
        shape_player_init(&spark->animation, *particle_mgr_get_shape_anim(&g_particle_mgr, HELLFIRE_SPRITE_SPARK));
        copy_vec(spark->pos, scene->origin);
        sceVu0UnitMatrix(turn);
        sceVu0RotMatrixY(turn, turn, op_random(3.1415927f));
        radius[2] = op_random(80.0f);
        sceVu0ApplyMatrix(spread, turn, radius);
        spark->pos[0] += spread[0];
        spark->pos[1] += op_random(40.0f);
        spark->pos[2] += spread[2];
        spark->velocity[0] = spread[0] * (op_random_p(0.01f) + 0.03f);
        spark->velocity[1] = -op_random_p(5.0f);
        spark->velocity[2] = spread[2] * (op_random_p(0.01f) + 0.03f);
        spark->angle = op_random(3.1415927f);
        spark->acceleration[0] = spark->velocity[0] * -0.01f;
        spark->acceleration[1] = 0.1f;
        spark->acceleration[2] = spark->velocity[2] * -0.01f;
        spark->accelerationScale = 1.0f;
        spark->baseScale = (op_random(0.2f) + 1.0f) * 0.15f;
        spark->scaleFactor = 0.5f;
        spark->scaleDuration = 0x40;
        spark->scaleFrame = 0;
        spark->life = 0x40;
        spark->colorDuration = 0x40;
        spark->endColor.rgba[3] = 0;
        spark->delay = 0;
    }
}

void hellfire_hand_sparks_task(P8Task *task)
{
    float bonePos[4][4];
    float (*bone)[4];
    float groundY;
    int i;

    if (task->arg.half[0] > 0) {
        task->arg.half[0]--;
        return;
    }
    task->arg.half[1]--;
    if (task->arg.half[1] <= 0) {
        effect_task_free(task);
        return;
    }

    effect_target_get_bone_pos(-1, 0x11, 0, bonePos[0]);
    effect_target_get_bone_pos(-1, 0x37, 0, bonePos[1]);
    effect_target_get_bone_pos(-1, 0x92, 0, bonePos[2]);
    effect_target_get_bone_pos(-1, 0xA3, 0, bonePos[3]);

    groundY = effect_target_get_ground_y(-1) - 2.0f;
    bone = bonePos;
    for (i = 0; i < 2; bone++, i++) { /* only the first two, the bones of hellfire_hand_flames_start */
        AnimatedParticleSlot *spark;
        if ((*bone)[1] < groundY) {
            continue;
        }
        spark = animated_particle_pool_alloc();
        if (spark == 0) {
            break;
        }
        shape_player_init(&spark->animation, *particle_mgr_get_shape_anim(&g_particle_mgr, HELLFIRE_SPRITE_LIMB_SPARK));
        copy_vec(spark->pos, *bone);
        spark->pos[0] += op_random(1.0f);
        spark->pos[1] = groundY - 1.0f;
        spark->pos[2] += op_random(1.0f);
        spark->velocity[0] = op_random(0.15f);
        spark->velocity[1] = op_random(0.04f) + -0.08f;
        spark->velocity[2] = op_random(0.15f);
        spark->angle = op_random(3.1415927f);
        spark->acceleration[0] = 0.0f;
        spark->acceleration[1] = 0.0001f;
        spark->acceleration[2] = 0.0f;
        spark->accelerationScale = 1.0f;
        spark->baseScale = (op_random(0.2f) + 1.0f) * 0.35f;
        spark->life = 0x20;
        spark->colorDuration = 0x20;
        spark->endColor.rgba[3] = 0;
        spark->delay = 0;
    }
}
