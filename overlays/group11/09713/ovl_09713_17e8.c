#include "common.h"

#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"
extern float g_tail_red_spawn_count;
extern float g_tail_white_spawn_count;
extern u8 *g_anim_particle_packet_ptr;
extern struct ShapeDrawWork g_shape_draw_work;
extern int g_tail_active_count;
extern float g_spirit_path_pos[];
extern char g_msg_packet_oanm_overflow[];

extern int anim_particle_pool_count_active(AnimatedParticlePool *);

int yu_yevon_s1_tail_genko_update(void)
{
    float pos[4];
    int i;

    sceVu0CopyVector(pos, g_spirit_path_pos);
    g_tail_red_spawn_count = (g_tail_red_spawn_count < 1.0f) ? 1.0f : ((g_tail_red_spawn_count > 50.0f) ? 50.0f : g_tail_red_spawn_count);
    g_tail_white_spawn_count = (g_tail_white_spawn_count < 1.0f) ? 1.0f : ((g_tail_white_spawn_count > 50.0f) ? 50.0f : g_tail_white_spawn_count);

    for (i = 0; i < (int)g_tail_red_spawn_count; i++) {
        yu_yevon_tail_genko_spawn_red(&g_tail_particle_pool, g_tail_red_shape_anim, pos);
    }
    for (i = 0; i < (int)g_tail_white_spawn_count; i++) {
        yu_yevon_tail_genko_spawn_white(&g_tail_particle_pool, g_tail_white_shape_anim, pos);
    }
    anim_particle_pool_update(&g_tail_particle_pool);
    g_tail_active_count = anim_particle_pool_count_active(&g_tail_particle_pool);
    {
        u8 *packet = g_anim_particle_packet_ptr;
        packet = anim_particle_pool_draw(&g_tail_particle_pool, &g_shape_draw_work, packet, 0.0f);
        g_anim_particle_packet_ptr = packet;
        if (packet >= g_anim_particle_packet_buf + 0x100000) {
            effect_debug_error(g_msg_packet_oanm_overflow);
        }
    }
    sceGsSyncPath(0, 0);
    return 1;
}
