#ifndef FFX_MACALANIA_SPRING_PARTICLES_H
#define FFX_MACALANIA_SPRING_PARTICLES_H

/* The particles of the scenes at the spring of Macalania (09708, 09709, 09710), which have the same particle file.
 * The names follow the debug messages of the functions that start them; "hamon" there is RIPPLE here. */
enum SpringParticle {
    SPRING_PARTICLE_LIMB_RIPPLE = 3,    /* "leg" in 09708, "handhamon" in 09710 */
    SPRING_PARTICLE_MOVE = 4,           /* "legmove", "swimmove", "move": behind somebody who moves in the water */
    SPRING_PARTICLE_RIPPLE_LIGHT = 5,
    SPRING_PARTICLE_DIVE = 6,
    SPRING_PARTICLE_SPLASH = 7,         /* of a dive, on coming up, at the head */
    SPRING_PARTICLE_HAND_SPLASH_0 = 8,  /* the number is the index of the slot */
    SPRING_PARTICLE_HAND_SPLASH_1 = 9,  /* only waves that run away, no drops */
    SPRING_PARTICLE_FLOATMOVE = 10,
    SPRING_PARTICLE_HAND = 11,          /* "splash_hand" in 09709, "yuna_hand" in 09710 */
    SPRING_PARTICLE_RIPPLE = 13         /* also "swim" in 09709 */
};

#endif
