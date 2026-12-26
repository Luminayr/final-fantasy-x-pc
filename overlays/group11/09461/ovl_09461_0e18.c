/* Overlay 09461: Stone Breath, the breath: each frame it sends two clouds, two puffs of smoke and one drop from the
 * mouth of the caster (bone 11) in one direction, drawn at random from a fan that widens in the first 60 frames. */
#include "impact_particle.h"
#include "vu0.h"
#include "p8_math.h"
#include "ffx/oef2.h"

#include "ovl_resident.h"
#include "../../types/Vec128.h"
#include "p8_api.h"

extern s32 g_breath_start_delay;
extern s32 g_breath_emit_frames;
extern s32 g_breath_widen_frames;
extern s32 g_breath_travel_frames;
extern struct Oef2Hdr g_effect_oef2_data;
extern struct P8PppMgr g_particle_mgr;

extern ScaledBreathParticle *scaled_breath_particle_pool_alloc(void);

static inline void *effect_data_get(void *resource, s32 table, s32 index)
{
    return op_oef2_a_get(resource, table, index);
}

void stone_breath_emit_cloud_step(void)
{
    ShapeAnimation *animation;
    float direction[4][4];
    Vec128 mouth;
    s32 widenLeft;
    float t;
    float spread;
    float pitch;
    float yaw;
    s32 travelFrames;
    s32 i;

    if (g_breath_start_delay > 0) {
        g_breath_start_delay--;
        return;
    }
    if (g_breath_emit_frames <= 0) {
        return;
    }
    g_breath_emit_frames--;
    if (g_breath_widen_frames > 0) {
        g_breath_widen_frames--;
    }
    /* the fan opens from 18 to 45 degrees to either side */
    widenLeft = g_breath_widen_frames;
    t = (float)widenLeft / 60.0f;
    spread = (1.0f - t) * 0.7853981852531433f + t * 0.3141592741012573f;
    /* one direction for everything in this frame: pitch from -9 to 18 degrees, yaw anywhere in the fan */
    effect_target_get_bone_pos(-1, 11, 0, mouth.v);
    pitch = 0.0f;
    yaw = effect_target_get_yaw(-1);
    pitch += op_random(0.15707963705062866f) + op_random_p(0.15707963705062866f);
    yaw += op_random(spread);
    pitch = wrapped_angle(pitch);
    yaw = wrapped_angle(yaw + PI);

    sceVu0UnitMatrix(direction);
    sceVu0RotMatrixX(direction, direction, pitch);
    sceVu0RotMatrixY(direction, direction, yaw);

    travelFrames = g_breath_travel_frames;

    for (i = 0; i < 2; i++) {
        {
            /* a cloud, grows to ten times its first size in 10 frames */
            ScaledBreathParticle *cloud = scaled_breath_particle_pool_alloc();
            float scale;
            if (cloud == 0) {
                return;
            }
            animation = effect_data_get(&g_effect_oef2_data, OEF2_TABLE_DATA, 0);
            copy_vec(cloud->motion.position, mouth.v);
            cloud->motion.velocity[0] = 0.0f;
            cloud->motion.velocity[1] = 0.0f;
            cloud->motion.velocity[2] = op_random(1.5f) + 6.0f;
            cloud->motion.velocity[3] = 0.0f;
            sceVu0ApplyMatrix(cloud->motion.velocity, direction, cloud->motion.velocity);
            cloud->motion.velocity[3] = op_random(PI);
            cloud->motion.acceleration[0] = 0.0f;
            cloud->motion.acceleration[1] = 0.0f;
            cloud->motion.acceleration[2] = 0.0f;
            cloud->motion.acceleration[3] = 1.0f;
            cloud->motion.colorHold = (float)travelFrames;
            shape_player_init(&cloud->motion.animation, animation);
            cloud->motion.startColor.rgba[2] = 0x60;
            cloud->motion.startColor.rgba[3] = (rand() % 0x41) + 0x20;
            cloud->motion.endColor.rgba[3] = 0;
            cloud->colorDuration = 8;
            scale = (op_random_p(1.0f) + 1.0f) * 0.30000001192092896f;
            cloud->delay = 0;
            cloud->startScale = 0.10000000149011612f;
            cloud->endScale = 1.0f;
            cloud->scaleDuration = 10;
            cloud->scaleFrame = 0;
            cloud->zOffset = -5.0f;
            cloud->scale = scale;
            cloud->floorY = scale * -18.0f;
        }

        {
            /* a puff of smoke, a little slower */
            ScaledBreathParticle *smoke = scaled_breath_particle_pool_alloc();
            float scale;
            if (smoke == 0) {
                return;
            }
            animation = *particle_mgr_get_shape_anim(&g_particle_mgr, 1);
            copy_vec(smoke->motion.position, mouth.v);
            smoke->motion.velocity[0] = 0.0f;
            smoke->motion.velocity[1] = 0.0f;
            smoke->motion.velocity[2] = op_random(1.0f) + 4.800000190734863f;
            smoke->motion.velocity[3] = 0.0f;
            sceVu0ApplyMatrix(smoke->motion.velocity, direction, smoke->motion.velocity);
            smoke->motion.velocity[3] = op_random(PI);
            smoke->motion.acceleration[0] = 0.0f;
            smoke->motion.acceleration[1] = 0.0f;
            smoke->motion.acceleration[2] = 0.0f;
            smoke->motion.acceleration[3] = 1.0f;
            smoke->motion.colorHold = (float)travelFrames;
            shape_player_init(&smoke->motion.animation, animation);
            smoke->motion.endColor.rgba[3] = 0;
            smoke->colorDuration = 8;
            scale = (op_random_p(1.0f) + 1.0f) * 0.699999988079071f;
            smoke->startScale = 0.10000000149011612f;
            smoke->scaleDuration = 10;
            smoke->zOffset = -5.0f;
            smoke->delay = 0;
            smoke->scale = scale;
            smoke->endScale = 1.0f;
            smoke->scaleFrame = 0;
            smoke->floorY = scale * -10.0f;
        }
    }

    {
        /* one drop, much faster; it falls, and no ground stops it */
        ScaledBreathParticle *drop = scaled_breath_particle_pool_alloc();
        float scale;
        if (drop == 0) {
            return;
        }
        animation = *particle_mgr_get_shape_anim(&g_particle_mgr, 2);
        copy_vec(drop->motion.position, mouth.v);
        drop->motion.velocity[0] = 0.0f;
        drop->motion.velocity[1] = 0.0f;
        drop->motion.velocity[2] = op_random(1.0f) + 16.799999237060547f;
        drop->motion.velocity[3] = 0.0f;
        sceVu0ApplyMatrix(drop->motion.velocity, direction, drop->motion.velocity);
        drop->motion.velocity[3] = op_random(PI);
        drop->motion.colorHold = (float)travelFrames;
        drop->motion.acceleration[0] = 0.0f;
        drop->motion.acceleration[2] = 0.0f;
        drop->motion.acceleration[3] = 1.0f;
        drop->motion.acceleration[1] = 0.20000000298023224f;
        shape_player_init(&drop->motion.animation, animation);
        drop->colorDuration = 8;
        drop->motion.endColor.rgba[3] = 0;
        scale = (op_random_p(0.5f) + 1.0f) * 0.009999999776482582f;
        drop->stopOnLastFrame = 1;
        drop->floorY = 1000.0f;
        drop->zOffset = 0.0f;
        drop->delay = 0;
        drop->scale = scale;
    }
}
