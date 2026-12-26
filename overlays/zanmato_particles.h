#ifndef FFX_ZANMATO_PARTICLES_H
#define FFX_ZANMATO_PARTICLES_H

/* The particles of Zanmato (09478, short 09654), named after the functions that start them. The two have the
 * same particle file, but no number is used in both. */
enum ZanmatoParticle {
    ZANMATO_PARTICLE_SLASH_WAVE = 0,          /* 09478 */
    ZANMATO_PARTICLE_DRAW_FLASH = 1,          /* 09478; at the hand when the sword is drawn */
    ZANMATO_PARTICLE_SHORT_OVERLAY = 2,       /* 09654; over the screen */
    ZANMATO_PARTICLE_DRAG_DUST = 3,           /* 09654; where the blade drags: dust, dark pieces and a ring */
    ZANMATO_PARTICLE_FOOT_DUST = 4,           /* 09654 */
    ZANMATO_PARTICLE_SLASH_FLASH = 5,         /* 09478 */
    ZANMATO_PARTICLE_SHORT_SCREEN_SLASH = 6,  /* 09654 */
    ZANMATO_PARTICLE_SCREEN_SLASH = 7,        /* 09478 */
    ZANMATO_PARTICLE_OVERLAY = 8,             /* 09478; over the screen */
    ZANMATO_PARTICLE_SLASH_GROUND = 9         /* 09478; at the feet, 60 frames after SLASH_FLASH */
};

/* Sprites in OEF2_TABLE_DATA, the same in both effects, named after their pictures. */
enum ZanmatoSprite {
    ZANMATO_SPRITE_SMOKE = 0,   /* a pale puff; at the tip of the blade */
    ZANMATO_SPRITE_BLOOD = 1,   /* the same puff, subtracted so that only red is left; at a target that is cut */
    ZANMATO_SPRITE_SPARK = 2    /* an orange point of light that goes out; together with BLOOD */
};

enum {
    ZANMATO_MODEL_SWORD = 0x3018
};

#endif
