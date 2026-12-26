/* Effect 09682: starts particle `idx` of the scene with place, size and yaw from g_particle_spawn_table. The second
 * function takes the number from register 0 of the script. */
#include "p8_types.h"
#include "effect_script.h"
#include "particle_spawn.h"
#include "vu0.h"

extern ParticleSpawnScene *g_scene_work;
extern ParticleSpawn g_particle_spawn_table[];
extern P8PppMgr g_particle_mgr;

extern P8PObj *particle_mgr_start(P8PppMgr *, P8PObj *, int, float, int, int, void *);

P8PObj *znkd_shatter_start_entry(int idx)
{
    ParticleSpawn *entry = &g_particle_spawn_table[idx];
    P8PObj *particle = &g_scene_work->particles[idx];
    P8Vec *dst;

    particle_mgr_start(&g_particle_mgr, particle, entry->resource, entry->scale, 0, 0, 0);
    dst = &particle->trans;
    MMI_COPY_VEC_A3(dst, &entry->position);
    particle->rot.v.y = entry->yaw;
    return particle;
}

void znkd_shatter_start_cb(EffectScript *script)
{
    znkd_shatter_start_entry(script->reg[0].number);
}
