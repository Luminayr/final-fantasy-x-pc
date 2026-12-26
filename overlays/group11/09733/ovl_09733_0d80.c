/* Effect 09733: starts a particle part at its place in g_explosion_spawn_table. The part ends after 164 frames and
 * fades out in the last 64 of them. The script starts only part 0. */

#include "particle_spawn.h"
#include "vu0.h"

extern ParticleSpawnScene3 *g_scene_work;
extern P8PppMgr g_particle_mgr;
extern ParticleSpawn g_explosion_spawn_table[];

extern P8PObj *particle_mgr_start(P8PppMgr *, P8PObj *, int, float, int, int, void *);

P8PObj *overpass_expl2_start_entry(int index)
{
    ParticleSpawn *entry = &g_explosion_spawn_table[index];
    P8PObj *ctx = &g_scene_work->particles[index];

    particle_mgr_start(&g_particle_mgr, ctx, entry->resource, entry->scale, 0, 0, 0);
    MMI_COPY_VEC_A3(&ctx->trans, &entry->position);
    ctx->rot.v.y = entry->yaw;
    return ctx;
}

/* x at t = d, 0 at t = 0. */
static inline int lerp_int(int x, int t, int d)
{
    return (t * x) / d;
}

void overpass_expl2_fade_cb(P8PObj *ctx)
{
    int left = --ctx->param.countdown;

    if (left < 64) {
        if (left > 0) {
            int level = lerp_int(4096, left, 64);
            ctx->channels[3] = level;
            ctx->channels[2] = level;
            ctx->channels[1] = level;
            ctx->channels[0] = level;
            return;
        }
        ctx->flags |= 0x4000;
    }
}

void overpass_expl2_start_fade(int index, int delay)
{
    P8PObj *ctx = overpass_expl2_start_entry(index);

    ctx->param.countdown = delay + 164;
    ctx->on_tick = overpass_expl2_fade_cb;
}

void overpass_expl2_start_default(void)
{
    overpass_expl2_start_fade(0, 0);
}
