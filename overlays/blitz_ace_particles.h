#ifndef FFX_BLITZ_ACE_PARTICLES_H
#define FFX_BLITZ_ACE_PARTICLES_H

/* The particles of Blitz Ace (09437, under water 09494), named after the functions that start them. */
enum BlitzAceParticle {
    BLITZ_ACE_PARTICLE_LANDING = 0,         /* with the motion of the landing */
    BLITZ_ACE_PARTICLE_BALL_TRAIL = 1,
    BLITZ_ACE_PARTICLE_DASH_UNDERWATER = 2,
    BLITZ_ACE_PARTICLE_HIT = 3,             /* under water, or the target flies */
    BLITZ_ACE_PARTICLE_HIT_GROUND = 4,      /* the target stands on the ground */
    BLITZ_ACE_PARTICLE_KICK_FLASH = 5,
    BLITZ_ACE_PARTICLE_SLASH = 6,
    BLITZ_ACE_PARTICLE_SPEEDLINES = 7,
    BLITZ_ACE_PARTICLE_BACKFLIP = 8,
    BLITZ_ACE_PARTICLE_DUST = 9,            /* at the feet, not under water */
    BLITZ_ACE_PARTICLE_DASH = 10,
    BLITZ_ACE_PARTICLE_BALL_RING = 11       /* a pale ring across the path of the ball, one every third frame */
};

enum { BLITZ_ACE_SPRITE_SPARK = 7 };        /* in the particle file, around the ball */
enum { BLITZ_ACE_MODEL_BALL = 0x4029 };

#endif
