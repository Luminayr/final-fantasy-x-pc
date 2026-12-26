/* Effect 09419 (event scene, escape from Geosgano): the bubbles at bone 1 of Tidus. 12 appear in each frame
 * from 58, where the first timeline starts this update, to 79, and once effect flag 1 is set 15 more in each of the
 * first 25 frames of the second. Then the alpha of each is set from its age, and all are moved and drawn. Flag 2 ends
 * it. */
#include "animated_particle.h"

#include "ovl_resident.h"
#include "externs.h"
#include "timed_effect.h"
extern float g_bubble_alpha_curve[];
extern ShapeDrawWork g_shape_draw_work;
extern ShapeAnimation *g_bubble_shape_anim;
struct Chr;
extern struct Chr *g_tidus_chr;
extern TtRing g_s0_tt_scene;
extern TtRing g_s1_tt_scene;
extern char g_msg_empty[];

extern AnimatedParticle *geosgano_escape_spawn_tidus_bubble(AnimatedParticlePool *, ShapeAnimation *, struct Vec4 *);
extern AnimatedParticle *geosgano_escape_spawn_tidus_burst_bubble(AnimatedParticlePool *, ShapeAnimation *, struct Vec4 *);
extern void anim_particle_pool_update(AnimatedParticlePool *);
extern void *anim_particle_pool_draw(AnimatedParticlePool *, ShapeDrawParams *, void *, float);
struct Vec4;

int geosgano_escape_tidus_bubble_update(AnimatedParticlePool *pool)
{
    Vec4 pos;
    int i;
    AnimatedParticle *particle;

    Ch_ElemGetPos(g_tidus_chr, 1, 0, &pos);
    if (g_s0_tt_scene.frame < 0x50) {
        for (i = 0; i < 12; i++) {
            geosgano_escape_spawn_tidus_bubble(pool, g_bubble_shape_anim, &pos);
        }
    }
    if (AtelGetEffectFlag(1) != 0 && g_s1_tt_scene.frame < 0x19) {
        for (i = 0; i < 15; i++) {
            geosgano_escape_spawn_tidus_burst_bubble(pool, g_bubble_shape_anim, &pos);
        }
    }
    particle = pool->items;
    for (i = 0; i < pool->count; i++, particle++) {
        if (particle->active != 0) {
            int index = 32 - particle->remaining;
            particle->anim.alpha = g_bubble_alpha_curve[index];
            if (index >= 32) {
                effect_debug_error(g_msg_empty);
            } else if (index < 0) {
                effect_debug_error(g_msg_empty);
            }
        }
    }
    anim_particle_pool_update(pool);
    {
        void *packet = g_anim_particle_packet_ptr;

        g_anim_particle_packet_ptr = anim_particle_pool_draw(pool, &g_shape_draw_work.draw, packet, 50.0f);
    }
    return AtelGetEffectFlag(2) == 0;
}
