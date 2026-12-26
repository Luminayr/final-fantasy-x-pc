#include "vu0.h"
#include "p8_particle_setup.h"
#include "animated_particle_slot.h"
#include "effect_motion_types.h"
#include "ovl_resident.h"
#include "p8_api.h"
#include "zanmato_particles.h"

struct Oef2Hdr;
extern struct Oef2Hdr g_effect_oef2_data;

void zanmato_spawn_slice_sparks(int target_idx, int alpha, float height)
{
    EffectVec pos;
    int i;

    effect_target_get_pos(target_idx, &pos, 0);
    pos.y = height;
    i = 0;
    do { /* DEBT(FAKE): runs once; without the loop 72 off, as a for 12 */
        AnimatedParticleSlot *particle = animated_particle_pool_alloc();
        if (particle == 0) {
            break;
        }
        shape_player_init(&particle->animation, op_oef2_a_get(&g_effect_oef2_data, OEF2_TABLE_DATA, ZANMATO_SPRITE_BLOOD));
        MMI_COPY_VEC_A3(&particle->pos, &pos);
        particle->pos[0] += op_random(2.0f);
        particle->pos[1] += op_random(2.0f);
        particle->pos[2] += op_random(2.0f);
        particle->velocity[0] = op_random(0.1f);
        particle->velocity[1] = op_random(0.1f);
        particle->velocity[2] = op_random(0.1f);
        particle->angle = op_random(3.1415927f);
        particle->acceleration[0] = particle->velocity[0] * -0.01f;
        particle->acceleration[1] = 0.01f;
        particle->acceleration[2] = particle->velocity[2] * -0.01f;
        particle->accelerationScale = 1.0f;
        particle->baseScale = op_random(0.025f) + 0.15f;
        particle->endColor.rgba[3] = alpha;
        particle->colorDuration = 0;
        particle->life = 0x20;

        particle = animated_particle_pool_alloc();
        if (particle == 0) {
            break;
        }
        shape_player_init(&particle->animation, op_oef2_a_get(&g_effect_oef2_data, OEF2_TABLE_DATA, ZANMATO_SPRITE_SPARK));
        MMI_COPY_VEC_A3(&particle->pos, &pos);
        particle->pos[0] += op_random(2.0f);
        particle->pos[1] += op_random(2.0f);
        particle->pos[2] += op_random(2.0f);
        particle->velocity[0] = op_random(0.5f);
        particle->velocity[1] = op_random(0.1f);
        particle->velocity[2] = op_random(0.5f);
        particle->angle = op_random(3.1415927f);
        particle->acceleration[0] = particle->velocity[0] * -0.01f;
        particle->acceleration[1] = 0.01f;
        particle->acceleration[2] = particle->velocity[2] * -0.01f;
        particle->accelerationScale = 1.0f;
        particle->baseScale = op_random(0.025f) + 0.15f;
        particle->endColor.rgba[3] = alpha;
        particle->colorDuration = 0;
        particle->life = 0x1B;
    } while (++i < 1);
}
