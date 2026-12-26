#ifndef OVL_09411_EXTERNS_H
#define OVL_09411_EXTERNS_H

/* Shared extern declarations for overlay container 09411. */
extern void *particle_mgr_start(void *, void *, int, float, int, int, void *);
extern struct P8PppMgr g_particle_mgr;

/* The particles of the effect, named after the functions that start them. */
enum KlikkAppearParticle {
    KLIKK_APPEAR_PARTICLE_RIPPLES = 0,
    KLIKK_APPEAR_PARTICLE_SPRAY = 2,
    KLIKK_APPEAR_PARTICLE_SPLASH = 4
};

/* Sprites in OEF2_TABLE_DATA, named after their pictures. */
enum {
    KLIKK_APPEAR_SPRITE_DUST = 0,   /* a brown cloud; slow, scale 0.1 to 0.15 */
    KLIKK_APPEAR_SPRITE_STONE = 1   /* falls fast, scale 0.005 to 0.0075, gone after 16 frames */
};

#endif /* OVL_09411_EXTERNS_H */
