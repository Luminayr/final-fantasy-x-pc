#ifndef OVL_09429_EXTERNS_H
#define OVL_09429_EXTERNS_H

/* Shared extern declarations for overlay container 09429. */
extern int g_ray_emit_interval_timer;
extern int g_ray_emit_delay_frames;
extern int g_ray_emit_frames_left;
extern int g_attached_particle_pool_size;
extern int g_active_particle_count;

/* The particles of the effect, named after the functions that start them. */
enum RainbowParticle {
    RAINBOW_PARTICLE_RAY = 0,          /* at the targets, and around them */
    RAINBOW_PARTICLE_CASTER_GLOW = 1   /* at 22 bones of the caster; the name is guessed */
};

/* Sprites in the particle file. */
enum {
    RAINBOW_SPRITE_CASTER_GLOW = 3   /* at the same bones */
};

#endif /* OVL_09429_EXTERNS_H */
