#ifndef OVL_09531_EXTERNS_H
#define OVL_09531_EXTERNS_H

/* Shared extern declarations for overlay container 09531. */
extern int g_effect_id;
extern struct Chr *g_ball_chr;
extern int g_effect_frame;
extern unsigned char *g_ppp_packet_buf;

/* The particles of the effect, named after the debug messages of the functions that start them. */
enum BesaidSwimParticle {
    BESAID_SWIM_PARTICLE_SPLASH = 0,
    BESAID_SWIM_PARTICLE_HEADING = 1
};

#endif /* OVL_09531_EXTERNS_H */
