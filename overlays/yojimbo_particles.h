#ifndef FFX_YOJIMBO_PARTICLES_H
#define FFX_YOJIMBO_PARTICLES_H

/* The particles of the summon of Yojimbo (09474, short 09644, the dark one 09632), which have the same particle
 * file. The names follow the functions that start them. */
enum YojimboParticle {
    YOJIMBO_PARTICLE_MIST = 0,          /* large pale pink mist that rises; always together with the petals */
    YOJIMBO_PARTICLE_PETALS = 1,        /* small petals that fall */
    YOJIMBO_PARTICLE_STAFF_GATHER = 2,  /* bluish sparks that are drawn to the place where the tip of the staff was */
    YOJIMBO_PARTICLE_STAFF_GLOW = 3,    /* follows the tip of the staff for 121 frames */
    YOJIMBO_PARTICLE_AURA = 4,          /* at the feet of Yuna: rings and mist, then a burst */
    YOJIMBO_PARTICLE_STAFF_BURST = 6,
    YOJIMBO_PARTICLE_LIGHTS = 7,        /* three petals that fall and light the surroundings */
    YOJIMBO_PARTICLE_PORTAL = 8
};

enum { YOJIMBO_SPRITE_SPARK = 0 };      /* at the staff, in OEF2_TABLE_DATA */
enum { YOJIMBO_MODEL_GATE = 0x3016 };

#endif
