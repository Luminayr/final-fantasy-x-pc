#ifndef OVL_09424_EXTERNS_H
#define OVL_09424_EXTERNS_H

/* Shared extern declarations for overlay container 09424. */
extern struct P8PppMgr g_particle_mgr;
extern unsigned char *g_ppp_packet_buf;
extern void desperado_get_muzzle_pos(float *);
extern void effect_target_get_pos(int, void *, int);
extern void effect_target_get_bone_pos(int, int, void *, void *);

/* The particles of the effect, named after the functions that start them. */
enum DesperadoParticle {
    DESPERADO_PARTICLE_MUZZLE_GLOW = 0,   /* follows the muzzle from the start; the name is guessed */
    DESPERADO_PARTICLE_BULLET = 1,
    DESPERADO_PARTICLE_MUZZLE_FLASH = 2,  /* one for each shot */
    DESPERADO_PARTICLE_IMPACT = 3
};

#endif /* OVL_09424_EXTERNS_H */
