#ifndef OVL_09521_EXTERNS_H
#define OVL_09521_EXTERNS_H

#include "animated_particle.h"
#include "p8_api.h"
#include "timed_effect.h"

/* Shared extern declarations for overlay container 09521. */
extern int g_motion_ready;
extern void *g_ppp_packet_buf;
extern void *g_anim_particle_packet_buf;
extern int g_effect_id;
extern void *g_splash_shape_anim; /* DEBT(TYPE): ShapeAnimation; with that type besaid_splash_effect_init is 12 instructions off */
extern ShapeDrawWork g_shape_draw_work;
extern AnimatedParticlePool g_splash_particle_pools[2];
struct Chr;
extern struct Chr *g_tidus_chr;
extern int g_effect_frame;
extern TtRing g_s1_tt_scene;
extern TtRing g_s2_tt_scene;
extern TtRing g_s3_tt_scene;
extern TtRing g_s4_tt_scene;
extern TtRing g_s5_tt_scene;

extern void besaid_splash_spawn_droplet(AnimatedParticlePool *, ShapeAnimation *, float *);
extern void besaid_splash_spawn_ball_spray(AnimatedParticlePool *, ShapeAnimation *, struct Vec4 *);

#endif /* OVL_09521_EXTERNS_H */
