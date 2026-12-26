/* Effect 09413: starts the particles half a unit above the ground under the actor, turned as he is. */
#include "p8_types.h"
#include "p8_api.h"

extern struct P8PppMgr g_particle_mgr;
extern P8PObj g_caster_particle;

void field_aura_start_cb(void)
{
    P8PObj *ctx = &g_caster_particle;

    particle_mgr_start(&g_particle_mgr, ctx, 0, 0.9f, 0, 0, 0);
    effect_target_get_pos(-1, &ctx->trans.v.x, 3);
    ctx->trans.v.y -= 0.5f;
    ctx->rot.v.y = effect_target_get_yaw(-1);
}
