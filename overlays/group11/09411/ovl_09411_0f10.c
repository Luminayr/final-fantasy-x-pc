/* Effect 09411 (event scene with Klikk): throws one to three slow sprites of dust and three small stones that fall
 * for 16 frames. */

#include "vu0.h"
#include "simple_particle.h"

#include "ovl_resident.h"
#include "p8_api.h"
#include "externs.h"
typedef unsigned int u128 __attribute__((mode(TI)));

struct Oef2Hdr;
extern struct Oef2Hdr g_effect_oef2_data;

void klikk_appear_emit_dust(u128 *src)
{
    int i;
    int count = rand() % 3 + 1;
    SimpleParticle *particle;

    for (i = 0; i < count; i++) {
        particle = simple_particle_pool_alloc();
        if (particle == 0) {
            return;
        }
        shape_player_init(particle, op_oef2_a_get(&g_effect_oef2_data, 9, KLIKK_APPEAR_SPRITE_DUST));
        MMI_COPY_VEC_A3(&particle->shape.position, src);
        particle->shape.velocity[0] = op_random(0.4f);
        particle->shape.velocity[1] = op_random(0.4f);
        particle->shape.velocity[2] = op_random(0.4f);
        particle->shape.angle = op_random(6.2831855f);
        {
            float scale = (op_random_p(0.5f) + 1.0f) * 0.1f;
            particle->shape.zOffset = -10.0f;
            particle->shape.life = -1;
            particle->shape.colorDuration = 0;
            particle->shape.endColor.rgba[3] = 0x20;
            particle->flags = 1;
            particle->shape.scale = scale;
        }
    }

    for (i = 0; i < 3; i++) {
        particle = simple_particle_pool_alloc();
        if (particle == 0) {
            return;
        }
        shape_player_init(particle, op_oef2_a_get(&g_effect_oef2_data, 9, KLIKK_APPEAR_SPRITE_STONE));
        MMI_COPY_VEC_A3(&particle->shape.position, src);
        particle->shape.velocity[0] = op_random(2.0f);
        particle->shape.velocity[1] = 2.0f;
        particle->shape.velocity[2] = op_random(2.0f);
        particle->shape.angle = op_random(6.2831855f);
        {
            float scale = (op_random_p(0.5f) + 1.0f) * 0.005f;
            particle->shape.zOffset = -10.0f;
            particle->shape.life = 0x10;
            particle->shape.colorDuration = 0x10;
            particle->shape.endColor.rgba[3] = 0;
            particle->flags = 1;
            particle->shape.scale = scale;
        }
    }
}
