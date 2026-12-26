/* One puff of smoke in each frame, 18 units ahead of monster 4; from effect flag 2 on three, at the model itself. */
#include "common.h"

#include "ovl_resident.h"
#include "externs.h"

struct Vec4;

extern void ss_liki_spawn_smoke_particle(AnimatedParticlePool *, ShapeAnimation *, struct Vec4 *, float *);

int ss_liki_smoke_update(AnimatedParticlePool *pool)
{
    Vec4 pos;
    float dir[4];

    Ch_ElemGetPos(g_monster4_chr, 0, 0, &pos);
    dir[0] = g_monster4_pos_history[0].x - g_monster4_pos_history[1].x;
    dir[1] = g_monster4_pos_history[0].y - g_monster4_pos_history[1].y;
    dir[2] = g_monster4_pos_history[0].z - g_monster4_pos_history[1].z;
    vec3_normalize_len(dir);
    if (AtelGetEffectFlag(2) == 0) {
        pos.x += dir[0] * 18.0f;
        pos.y += dir[1] * 18.0f;
        pos.z += dir[2] * 18.0f;
    }
    sceVu0ScaleVectorXYZ(dir, dir, -1.0f);
    if (AtelGetEffectFlag(2) != 0) {
        ss_liki_spawn_smoke_particle(pool, g_smoke_shape_anim, &pos, dir);
        ss_liki_spawn_smoke_particle(pool, g_smoke_shape_anim, &pos, dir);
    }
    ss_liki_spawn_smoke_particle(pool, g_smoke_shape_anim, &pos, dir);
    anim_particle_pool_update(pool);
    g_anim_particle_packet_ptr = anim_particle_pool_draw(pool, &g_shape_draw_work.draw, g_anim_particle_packet_ptr, 0.0f);
    return 1;
}
