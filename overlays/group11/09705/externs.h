#ifndef OVL_09705_EXTERNS_H
#define OVL_09705_EXTERNS_H

/* Shared extern declarations for overlay container 09705. */
extern int g_effect_frame;
extern char g_msg_weapon_num[];

/* The particles of the effect, named after the debug messages of the functions that start them:
 * "hikari" there is LIGHT here, "kirakira" is SPARKLE. */
enum MirrorParticle {
    MIRROR_PARTICLE_LIGHT = 0,
    MIRROR_PARTICLE_FLASH = 1,
    MIRROR_PARTICLE_SPARKLE = 2,
    MIRROR_PARTICLE_LIGHT2 = 3,
    MIRROR_PARTICLE_FLASH2 = 4,
    MIRROR_PARTICLE_SPARKLE2 = 5
};

#endif /* OVL_09705_EXTERNS_H */
