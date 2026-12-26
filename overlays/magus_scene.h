#ifndef FFX_MAGUS_SCENE_H
#define FFX_MAGUS_SCENE_H

#include "animated_trail.h"
#include "p8_effects.h"
#include "p8_types.h"
#include "color_track.h"
#include "effect_target_table.h"
#include "screen_projection.h"

/* The summon of the Magus Sisters (09555, 09646) and of the dark ones (09633). The sisters come as three models that
 * the scene loads itself; they take the chr ids 0x20 to 0x22 and are targets 3 (left), 4 (center) and 5 (right). */

/* The models of the three sisters: their place in the target list, their battle character and their model file. */
enum {
    MAGUS_LEFT_TARGET = 3, MAGUS_CENTER_TARGET, MAGUS_RIGHT_TARGET,
    MAGUS_LEFT_CHR = 0x20, MAGUS_CENTER_CHR, MAGUS_RIGHT_CHR,
    MAGUS_LEFT_MODEL = 0x301A, MAGUS_CENTER_MODEL, MAGUS_RIGHT_MODEL
};

#define MAGUS_MODELS (MAGUS_SISTERS + 3) /* pose of the model of the left sister */

typedef struct MagusParticle MagusParticle;
typedef void (*MagusParticleFn)(MagusParticle *);

/* P8PObj with its vectors as plain arrays: the code of these scenes does not match with the union P8Vec,
 * whose stores the compiler keeps in order with the integer stores around them. */
struct MagusParticle {
    u8 pad00[0x60];
    float scale[4];         /* 0x60 */
    u8 pad70[0x50];
    float rot[4];           /* 0xC0 */
    float trans[4];         /* 0xD0 */
    float offset[4];        /* 0xE0 */
    u8 padF0[0x14];
    MagusParticleFn on_tick;    /* 0x104 */
    u8 pad108[0x28];
};

/* The particles of the summon, named after the functions that start them. 09555, 09633 and 09646 have the same
 * particle file. */
enum MagusParticleId {
    MAGUS_PARTICLE_FORMATION = 0,       /* when all three have appeared */
    MAGUS_PARTICLE_REVEAL_CENTER = 1,
    MAGUS_PARTICLE_REVEAL_LEFT = 2,
    MAGUS_PARTICLE_REVEAL_RIGHT = 3,
    MAGUS_PARTICLE_AURA = 4,            /* one for each sister */
    MAGUS_PARTICLE_STAFF_GLOW = 5,
    MAGUS_PARTICLE_PILLAR_RIGHT = 6,
    MAGUS_PARTICLE_PILLAR_CENTER = 7,
    MAGUS_PARTICLE_PILLAR_LEFT = 8,
    MAGUS_PARTICLE_MAGIC_CIRCLE = 9,
    MAGUS_PARTICLE_LIGHTS_SINK = 10,        /* three lights with tails that sink over the place of the battle */
    MAGUS_PARTICLE_SKY_BACKDROP = 11,       /* sky and clouds, through which three lights fly */
    MAGUS_PARTICLE_RUSH = 12,               /* clouds and long streaks that rush by */
    MAGUS_PARTICLE_GLIDE_END = 13       /* where the left and the center sister come to a stop */
};

/* Sprites in the particle file, both at the tip of the staff. */
enum {
    MAGUS_SPRITE_SPARK = 2,
    MAGUS_SPRITE_STAFF_TRAIL = 10
};
enum { MAGUS_SPRITE_GLOW = 0 };         /* in OEF2_TABLE_DATA, also at the tip; a round white glow that goes out */

#endif
