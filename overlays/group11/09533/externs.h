#ifndef OVL_09533_EXTERNS_H
#define OVL_09533_EXTERNS_H

/* Shared extern declarations for overlay container 09533. */
#include "animated_particle.h"
#include "p8_api.h"

struct Chr;

extern ShapeDrawWork g_shape_draw_work;
extern void *g_anim_particle_packet_ptr;
extern ShapeAnimation *g_bubble_shape_anim;
extern ShapeAnimation *g_smoke_shape_anim;
extern struct Chr *g_monster4_chr;
extern Vec4 g_monster4_pos_history[10];     /* the newest first */
extern char g_msg_per_overflow[];

extern float vec3_normalize_len(float *);

/* The particles of the effect, named after the debug messages of the functions that start them. */
enum SsLikiParticle {
    SS_LIKI_PARTICLE_SIN_0 = 0,    /* of slot 0 */
    SS_LIKI_PARTICLE_SIN_1 = 1,
    SS_LIKI_PARTICLE_HIT = 2,
    SS_LIKI_PARTICLE_DOLPHIN = 3,
    SS_LIKI_PARTICLE_SPLASH = 4
};

/* Sprites in OEF2_TABLE_MODELS. */
enum {
    SS_LIKI_SPRITE_BUBBLE = 0,
    SS_LIKI_SPRITE_SMOKE = 1
};

#endif /* OVL_09533_EXTERNS_H */
