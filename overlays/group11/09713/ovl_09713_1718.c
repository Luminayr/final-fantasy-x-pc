#include "common.h"
#include "ffx/types.h"

#include "ovl_resident.h"
#include "externs.h"
#include "ffx/oef2.h"
#include "p8_api.h"
extern ShapeDrawWork g_shape_draw_work;
extern AnimatedParticle *g_tail_particles;
extern char g_msg_s1_tail_genko_init[];

int yu_yevon_s1_tail_genko_init(void)
{
    struct ShapeAnimation **red = &g_tail_red_shape_anim;
    struct ShapeAnimation **white = &g_tail_white_shape_anim;
    effect_debug_log(g_msg_s1_tail_genko_init);
    *red = op_oef2_a_get(g_effect_oef2, OEF2_TABLE_MODELS, YU_YEVON_SPRITE_TAIL_RED);
    *white = op_oef2_a_get(g_effect_oef2, OEF2_TABLE_MODELS, YU_YEVON_SPRITE_TAIL_WHITE);
    memset(&g_shape_draw_work, 0, sizeof(g_shape_draw_work));
    g_shape_draw_work.draw.color = 0x80808080;
    g_shape_draw_work.draw.flags = 0x80;
    anim_particle_pool_init(&g_tail_particle_pool, g_tail_particles, 500);
    anim_particle_pool_set_forces(&g_tail_particle_pool, 0.0f, 0.0f, 0);
    return 1;
}
