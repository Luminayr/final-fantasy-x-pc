/* Effect 09421 (Pollen, Goodnight): four spores a frame around the particle at the caster, up to its frame 26. They
 * fly apart, sink a little at first and then rise, and fade out within their 80 frames. */
#include "animated_particle_slot.h"

#include "vu0.h"
#include "pollen.h"

#include "ovl_resident.h"

void pollen_emit_spores_cb(P8PObj *particle)
{
    float *pos;
    int i;

    if (particle->frame >= 26) {
        particle->on_tick = 0;
    }
    pos = particle->trans.f;
    for (i = 0; i < 4; i++) {
        AnimatedParticleSlot *part = animated_particle_pool_alloc();
        int blue;
        if (part == 0) {
            break;
        }
        shape_player_init(&part->animation, *particle_mgr_get_shape_anim(&g_particle_mgr, 0));
        MMI_COPY_VEC_A3(part->pos, pos);
        part->pos[0] += op_random(4.0f);
        part->pos[1] += op_random(2.0f) + 4.0f;
        part->pos[2] += op_random(4.0f);
        part->velocity[0] = op_random(0.6f);
        part->velocity[1] = op_random_p(0.2f);
        part->velocity[2] = op_random(0.6f);
        part->angle = op_random(3.1415927410125732f);
        part->acceleration[0] = 0.0f;
        part->acceleration[1] = -0.03f;
        part->acceleration[2] = 0.0f;
        part->accelerationScale = 1.0f;
        part->baseScale = 0.07f;
        part->scaleFactor = 10.0f;
        part->scaleFrame = 0;
        part->life = 80;
        part->colorDuration = 80;
        part->scaleDuration = 32;
        part->startColor.rgba[0] = 176;
        part->startColor.rgba[1] = 176;
        blue = rand() % 16 + 56;
        part->startColor.rgba[2] = blue;
        part->startColor.rgba[3] = 96;
        part->endColor.rgba[0] = part->startColor.rgba[0];
        part->endColor.rgba[1] = part->startColor.rgba[1];
        part->endColor.rgba[2] = blue;
        part->endColor.rgba[3] = 0;
        part->delay = 0;
    }
}
