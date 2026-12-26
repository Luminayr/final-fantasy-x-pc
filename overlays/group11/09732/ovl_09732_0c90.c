#include "animated_particle_slot.h"
#include "p8_particle_setup.h"
#include "effect_script.h"
#include "particle_spawn.h"
#include "vu0.h"

#include "ovl_resident.h"
extern ParticleSpawnScene *g_scene_work;
extern ParticleSpawn g_explosion_spawn_table[];
extern P8PppMgr g_particle_mgr;
struct Oef2Hdr;
extern struct Oef2Hdr g_effect_oef2_data;
extern int g_debris_bone_ids[];

extern P8PObj *particle_mgr_start(P8PppMgr *, P8PObj *, int, float, int, int, void *);
extern AnimatedParticleSlot *animated_particle_pool_alloc(void);
extern void shape_player_init(ShapePlayer *, ShapeAnimation *);
extern void effect_target_get_bone_pos(int, int, void *, void *);

P8PObj *overpass_expl1_start_entry(int index)
{
    ParticleSpawn *spawn = &g_explosion_spawn_table[index];
    P8PObj *particle = &g_scene_work->particles[index];
    P8Vec *dst;

    particle_mgr_start(&g_particle_mgr, particle, spawn->resource, spawn->scale, 0, 0, 0);
    dst = &particle->trans;
    MMI_COPY_VEC_A3(dst, &spawn->position);
    particle->rot.v.y = spawn->yaw;
    return particle;
}

void overpass_expl1_start_cb(EffectScript *script)
{
    overpass_expl1_start_entry(script->reg[0].number);
}

void overpass_expl1_emit_debris(void)
{
    float offset[4];
    AnimatedParticleSlot *particle = animated_particle_pool_alloc();

    if (particle == 0) {
        return;
    }
    shape_player_init(&particle->animation, op_oef2_a_get(&g_effect_oef2_data, OEF2_TABLE_DATA, 0));
    offset[0] = op_random(2.0f) * 1000.0f;
    offset[1] = op_random(1.0f) * 1000.0f;
    offset[2] = op_random(1.0f) * 1000.0f;
    offset[3] = 1.0f;
    effect_target_get_bone_pos(-1, g_debris_bone_ids[rand() % 5], offset, particle);
    particle->velocity[0] = op_random(5.0f);
    particle->velocity[1] = -(op_random_p(5.0f) + 3.0f);
    particle->velocity[2] = op_random(5.0f);
    particle->angle = op_random(3.1415927f);
    particle->acceleration[0] = particle->velocity[0] * -op_random(0.02f);
    particle->acceleration[1] = 0.0f;
    particle->acceleration[2] = particle->velocity[2] * -op_random(0.02f);
    particle->accelerationScale = 1.0f;
    particle->baseScale = (op_random(0.2f) + 1.0f) * 0.2f;
    particle->life = -1;
    particle->colorDuration = 0;
}
