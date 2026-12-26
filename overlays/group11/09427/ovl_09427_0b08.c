/* Event scene 09427 (ice cracks on Lake Macalania): starts the particle effect at the origin of the scene. */
#include "p8_types.h"
#include "p8_api.h"

extern struct P8PppMgr g_particle_mgr;
extern P8PObj g_ice_crack_particle;

void ice_crack_start_cb(void)
{
    P8PObj *ctx = &g_ice_crack_particle;

    particle_mgr_start(&g_particle_mgr, ctx, 0, 1.0f, 0, 0, 0);
    ctx->trans.v.w = 1.0f;
    ctx->trans.v.y = 0.0f;
    ctx->trans.v.z = 0.0f;
    ctx->trans.v.x = 0.0f;
}
