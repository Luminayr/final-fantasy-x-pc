#include "animated_particle.h"
#include "common.h"
#include "ovl_resident.h"
#include "ffx/oef2.h"
#include "p8_api.h"
#include "externs.h"

extern struct Oef2Hdr *g_effect_oef2;
extern ShapeAnimation *g_bubble_shape_anim;
extern AnimatedParticle *g_bubble_particles;
extern AnimatedParticlePool g_bubble_pool;
extern char g_msg_s0_tida_bubble_init[];

int geosgano_escape_tidus_bubble_init(void)
{
    effect_debug_log(g_msg_s0_tida_bubble_init);
    g_bubble_shape_anim = op_oef2_a_get(g_effect_oef2, OEF2_TABLE_MODELS, ESCAPE_SPRITE_BUBBLE);
    anim_particle_pool_init(&g_bubble_pool, g_bubble_particles, 500);
    anim_particle_pool_set_forces(&g_bubble_pool, 0.0f, 0.0f, 0);
    return 1;
}
