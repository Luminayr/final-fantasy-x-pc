#include "particle_part_scene.h"
#include "animated_particle_slot.h"
#include "vector_ops.h"

#include "ovl_resident.h"
#include "p8_api.h"
#include "ifrit_particles.h"
extern PartScene9612 *g_scene_work;
extern struct P8PppMgr g_particle_mgr_cfg2;

void ifrit_summon_spawn_burst_rocks(void) {
    float unit[16];
    float turn[16];
    float radius[4];
    float direction[4];
    float pos[4];
    float *src_pos = g_scene_work->position;
    s32 i;
    s32 j;
    AnimatedParticleSlot *particle;

    radius[0] = 0.0f;
    radius[1] = 0.0f;
    radius[2] = 0.0f;
    radius[3] = 1.0f;

    copy_vec(pos, src_pos);
    pos[1] -= 42.0f;
    sceVu0UnitMatrix(unit);

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 60; j++) {
            particle = animated_particle_pool_alloc();
            if (particle == 0) {
                break;
            }
            shape_player_init(&particle->animation, *particle_mgr_get_shape_anim(&g_particle_mgr_cfg2, IFRIT_SPRITE_ROCK));
            sceVu0RotMatrixY(turn, unit, op_random(3.1415927f));
            radius[2] = op_random_p(50.0f) + op_random_p(50.0f) + 10.0f;
            sceVu0ApplyMatrix(direction, turn, radius);
            copy_vec(particle->pos, pos);
            particle->pos[0] += op_random(10.0f);
            particle->pos[1] += op_random(10.0f);
            particle->pos[2] += op_random(10.0f);
            particle->velocity[0] = direction[0] * 0.07f + op_random(1.0f);
            particle->velocity[1] = op_random(0.3f);
            particle->velocity[2] = direction[2] * 0.07f + op_random(1.0f);
            particle->angle = op_random(3.1415927f);
            particle->acceleration[0] = 0.0f;
            particle->acceleration[1] = 0.05f;
            particle->acceleration[2] = 0.0f;
            particle->accelerationScale = 1.0f;
            particle->baseScale = (op_random(0.4f) + 1.0f) * 0.02f;
            particle->life = 70;
            particle->colorDuration = 0;
            particle->delay = rand() % 5;
            particle->angularVelocity = op_random(0.62831855f);
        }
        copy_vec(pos, src_pos);
    }
}
