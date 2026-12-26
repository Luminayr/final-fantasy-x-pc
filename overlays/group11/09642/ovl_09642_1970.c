#include "scene.h"
#include "animated_particle_slot.h"

#include "ovl_resident.h"
#include "p8_api.h"
typedef __typeof__(((P8Vec *)0)->v) VecF;

extern P8PppMgr g_particle_mgr;
extern Scene9642 *g_scene_work;

void shiva_summon_short_cloak_sparkle_step(void)
{
    VecF rot;
    VecF offset;
    VecF bone_pos;
    Scene9642 *work = g_scene_work;

    rot.x = 0.0f;
    rot.y = work->heading;
    rot.z = 0.0f;
    rot.w = 0.0f;
    offset.x = 1.0f;
    offset.y = 0.0f;
    offset.z = 0.0f;
    offset.w = 1.0f;
    vec3_add_rotated_offset(&rot, &work->poses[2].position.v, &offset);

    if (work->emissionFrames > 0) {
        ShapeAnimation *animation;
        int i;

        work->emissionFrames--;
        animation = *particle_mgr_get_shape_anim(&g_particle_mgr, SHIVA_SPRITE_CLOAK_SPARKLE);
        for (i = 0; i < 2; i++) {
            AnimatedParticleSlot *particle = animated_particle_pool_alloc();
            if (particle == 0) {
                break;
            }
            shape_player_init(&particle->animation, animation);
            effect_target_get_bone_pos(1, rand() % 0x65 + 3, 0, &bone_pos);
            particle->pos[0] = bone_pos.x + op_random(5.0f);
            particle->pos[1] = bone_pos.y + op_random(5.0f);
            particle->pos[2] = bone_pos.z + op_random(5.0f);
            particle->pos[3] = 1.0f;
            particle->velocity[0] = op_random(0.25f);
            particle->velocity[1] = op_random(0.25f);
            particle->velocity[2] = op_random(0.25f);
            particle->angle = op_random(3.14159274f);
            particle->acceleration[0] = 0.0f;
            particle->acceleration[1] = 0.01f;
            particle->acceleration[2] = 0.0f;
            particle->accelerationScale = 1.0f;
            particle->baseScale = (op_random_p(0.8f) + 0.8f) * 0.02f;
            particle->life = 32;
            particle->colorDuration = 16;
            particle->colorFrame = -16;
            particle->endColor.rgba[3] = 0;
            particle->delay = 0;
        }
    }
}
