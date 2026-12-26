#include "p8_api.h"
#include "animated_particle.h"

#ifndef OVL_09713_EXTERNS_H
#define OVL_09713_EXTERNS_H

/* Shared extern declarations for overlay container 09713. */
extern struct HeapMgr *g_PppCurrentHeapMgr;
extern struct HeapMgr g_particle_heap_mgr;
extern unsigned char *g_anim_particle_packet_buf;
extern struct Oef2Hdr *g_effect_oef2;
extern int g_effect_frame;
extern struct ShapeAnimation *g_tail_red_shape_anim;
extern struct ShapeAnimation *g_tail_white_shape_anim;
extern AnimatedParticlePool g_tail_particle_pool;
struct PppMngFull;
extern void _pppAllFreePObject(struct PppMngFull *);

extern void yu_yevon_tail_genko_spawn_red(AnimatedParticlePool *, ShapeAnimation *, float *);
extern void yu_yevon_tail_genko_spawn_white(AnimatedParticlePool *, ShapeAnimation *, float *);

/* The particles of the effect, named after the debug messages of the functions that start them. */
enum YuYevonParticle {
    YU_YEVON_PARTICLE_FLASH = 0,
    YU_YEVON_PARTICLE_SPIRIT = 1,
    YU_YEVON_PARTICLE_SPIRIT2 = 2
};

/* Sprites in OEF2_TABLE_MODELS. */
enum {
    YU_YEVON_SPRITE_TAIL_RED = 0,    /* after the variables */
    YU_YEVON_SPRITE_TAIL_WHITE = 1
};

#endif /* OVL_09713_EXTERNS_H */
