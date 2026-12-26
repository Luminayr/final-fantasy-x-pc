/* Overlay 09649: Hellfire (short), six embers a frame around the targets, in two sizes. */
#include "animated_particle_slot.h"
#include "model_particle_scene.h"
#include "ffx/oef2.h"

#include "ovl_resident.h"
#include "vu0.h"
#include "p8_api.h"
static inline void copy_vec(void *dst, void *src) {
    MMI_COPY_VEC_A3(dst, src);
}

extern ParticleScene9649 *g_scene_work;
struct Oef2Hdr;
extern struct Oef2Hdr g_effect_oef2_data;

void hellfire_embers_emit_step(void) {
    float turn[4][4];
    float center[4];
    float spread[4];
    float radius[4];
    ParticleScene9649 *scene = g_scene_work;
    s32 i;

    radius[0] = 0.0f;
    radius[1] = 0.0f;
    radius[3] = 1.0f;
    effect_targets_get_center_pos(center);
    center[1] = 0.0f;

    for (i = 0; i < 3; i++) {
        AnimatedParticleSlot *ember = animated_particle_pool_alloc();
        if (ember == 0) {
            break;
        }
        {
            ShapeAnimation *animation = op_oef2_a_get(&g_effect_oef2_data, OEF2_TABLE_DATA, 1);
            shape_player_init(&ember->animation, animation);
        }
        sceVu0UnitMatrix(turn);
        sceVu0RotMatrixY(turn, turn, op_random(3.1415927f));
        /* a large one: to any side and downwards; it shrinks to nothing in 98 frames */
        radius[2] = op_random(100.0f) + op_random(50.0f);
        sceVu0ApplyMatrix(spread, turn, radius);
        copy_vec(ember->pos, center);
        ember->pos[0] += op_random(50.0f);
        ember->pos[1] = scene->origin[1] - op_random_p(10.0f) + 30.0f - 50.0f;
        ember->pos[2] += op_random(50.0f);
        ember->velocity[0] = spread[0] * 0.005f + op_random(0.1f);
        ember->velocity[1] = op_random_p(1.0f);
        ember->velocity[2] = spread[2] * 0.005f + op_random(0.1f);
        ember->angle = op_random(3.1415927f);
        ember->acceleration[0] = 0.0f;
        ember->acceleration[1] = 0.01f;
        ember->acceleration[2] = 0.0f;
        ember->accelerationScale = 1.0f;
        ember->baseScale = (op_random(0.2f) + 1.0f) * 0.1f;
        ember->delay = 0;
        ember->scaleFactor = 0.0f;
        ember->scaleFrame = 0;
        ember->colorDuration = 0;
        ember->scaleDuration = 98;
        ember->life = 98;

        ember = animated_particle_pool_alloc();
        if (ember == 0) {
            break;
        }
        {
            ShapeAnimation *animation = op_oef2_a_get(&g_effect_oef2_data, OEF2_TABLE_DATA, 0);
            shape_player_init(&ember->animation, animation);
        }
        sceVu0UnitMatrix(turn);
        sceVu0RotMatrixY(turn, turn, op_random(3.1415927f));
        /* a small one: dark gray, twice as fast to the side and soon downwards, for 80 frames */
        radius[2] = op_random(100.0f) + op_random(50.0f);
        sceVu0ApplyMatrix(spread, turn, radius);
        copy_vec(ember->pos, center);
        ember->pos[0] += op_random(50.0f);
        ember->pos[1] = scene->origin[1] - op_random_p(10.0f) + 30.0f - 50.0f;
        ember->pos[2] += op_random(50.0f);
        ember->velocity[0] = spread[0] * 0.01f + op_random(0.3f);
        ember->velocity[1] = op_random(0.15f);
        ember->velocity[2] = spread[2] * 0.01f + op_random(0.3f);
        ember->angle = op_random(3.1415927f);
        ember->acceleration[0] = 0.0f;
        ember->acceleration[1] = 0.035f;
        ember->acceleration[2] = 0.0f;
        ember->accelerationScale = 1.0f;
        ember->baseScale = (op_random(0.4f) + 1.0f) * 0.02f;
        ember->life = 80;
        ember->colorDuration = 0;
        ember->delay = 0;
        ember->endColor.rgba[0] = 40;
        ember->endColor.rgba[1] = 40;
        ember->endColor.rgba[2] = 40;
        ember->angularVelocity = op_random(0.62831855f);
    }
}
