#include "particle_part_scene.h"
#include "animated_particle_slot.h"

#include "vector_ops.h"
#include "ovl_resident.h"
#include "p8_api.h"
#include "ifrit_particles.h"
extern u8 g_particle_mgr_cfg1;
extern u8 g_particle_mgr_cfg2;
extern PartScene9612 *g_scene_work;

void ifrit_summon_spawn_rising_sparks(void) {
    float unit[16];
    float turn[16];
    float direction[4];
    float radius[4];
    PartScene9612 *scene = g_scene_work;
    int i, j;

    sceVu0UnitMatrix(unit);
    radius[0] = 0.0f;
    radius[1] = 0.0f;
    radius[3] = 1.0f;

    for (i = 0; i < 25; i++) {
        for (j = 0; j < 8; j++) {
            AnimatedParticleSlot *particle = animated_particle_pool_alloc();
            ShapeAnimation **shapes;
            float yaw;
            if (particle == 0) {
                break;
            }
            shapes = particle_mgr_get_shape_anim(&g_particle_mgr_cfg1, IFRIT_SPRITE_SPARK);
            shape_player_init(&particle->animation, *shapes);
            copy_vec(particle->pos, scene->position);
            particle->pos[1] += op_random(20.0f) - 30.0f;
            yaw = op_random(3.14159274f);
            sceVu0RotMatrixY(turn, unit, yaw);
            radius[2] = op_random(25.0f);
            sceVu0ApplyMatrix(direction, turn, radius);
            particle->pos[0] += direction[0];
            particle->pos[2] += direction[2];
            particle->velocity[0] = direction[0] * 0.015f + op_random(0.02f);
            particle->velocity[1] = -op_random_p(2.0f);
            particle->velocity[2] = direction[2] * 0.015f + op_random(0.02f);
            particle->angle = op_random(3.14159274f);
            particle->acceleration[0] = 0.0f;
            particle->acceleration[1] = op_random(0.01f) + 0.035f;
            particle->acceleration[2] = 0.0f;
            particle->accelerationScale = 1.0f;
            particle->baseScale = (op_random(0.2f) + 1.0f) * 0.03f;
            particle->scaleFactor = 0.0f;
            particle->scaleDuration = 140;
            particle->scaleFrame = 0;
            particle->life = 140;
            particle->colorDuration = 0;
            particle->delay = i;
        }
    }
}

void dark_ifrit_summon_ascent_step(void) {
    PartScene9612 *scene = g_scene_work;
    scene->position[1] -= 1.0f;
}

void ifrit_summon_pillar_flame_start(void) {
    PartScene9612 *scene = g_scene_work;
    P8PObj *obj = &scene->parts.objects[6];
    particle_mgr_start(&g_particle_mgr_cfg2, obj, IFRIT_PARTICLE_PILLAR_FLAME, 0.055f, 0, 0, 0);
    copy_vec(obj->trans.f, scene->position);
    obj->rot.v.y = scene->yaw;
    obj->trans.f[1] += 20.0f;
}
