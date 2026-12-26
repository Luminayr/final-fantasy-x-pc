#include "effect_script.h"
#include "p8_types.h"
#include "p8_api.h"
/* Effect 09523: starts and stops one of the four particles; its number comes from the effect script. */

extern P8PppMgr g_particle_mgr;
extern P8PObj g_explosion_particles[];

void baaj_door_expl_start_cb(EffectScript *script)
{
    P8PObj *ctx = &g_explosion_particles[script->reg[0].number];

    particle_mgr_start(&g_particle_mgr, ctx, 0, 0.03f, 0, 0, 0);
    ctx->trans.v.z = -190.0f;
    ctx->rot.v.y = 3.1415927f;
    ctx->trans.v.y = 0.0f;
    ctx->trans.v.x = 0.0f;
}

void baaj_door_expl_stop_cb(EffectScript *script)
{
    particle_mgr_free(&g_particle_mgr, &g_explosion_particles[script->reg[0].number]);
}
