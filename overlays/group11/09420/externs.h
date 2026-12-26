#ifndef OVL_09420_EXTERNS_H
#define OVL_09420_EXTERNS_H

/* Shared extern declarations for overlay container 09420. */
extern int g_motion_ready;
extern void *g_ppp_packet_buf;
extern void *g_anim_particle_packet_buf;
extern void *g_anim_particle_packet_ptr;
extern int g_effect_id;
extern struct Oef2Hdr *g_effect_oef2;
struct Chr;
extern struct Chr *g_monster_chr;
extern int g_effect_frame;

/* The particles in the file of the effect. The debug messages of the functions that start them have the original names;
 * a number at the end is the index of the slot. */
enum GeosganoParticle {
    GEOSGANO_PARTICLE_CRASH = 0,
    GEOSGANO_PARTICLE_NUKI = 1,         /* the word of the message; what it shows is not known, only its fixed place */
    GEOSGANO_PARTICLE_POLE_0 = 2,
    GEOSGANO_PARTICLE_POLE_1 = 3,
    GEOSGANO_PARTICLE_POLE_2 = 4,
    GEOSGANO_PARTICLE_SPLASH = 5,
    GEOSGANO_PARTICLE_LAKE_0 = 6,
    GEOSGANO_PARTICLE_FALLROCK_0 = 7,   /* also in slot 3 */
    GEOSGANO_PARTICLE_FALLROCK_1 = 8,
    GEOSGANO_PARTICLE_FALLROCK_2 = 9,
    GEOSGANO_PARTICLE_LAKE_1 = 10,
    GEOSGANO_PARTICLE_DISTORTION = 11,
    GEOSGANO_PARTICLE_ABSORB = 12,
    GEOSGANO_PARTICLE_ABSORB2 = 13,
    GEOSGANO_PARTICLE_ABSORB_CHANGE = 14, /* takes the place of ABSORB; a message calls it PPMID_FP_PDT_UZ_BAJ01 */
    GEOSGANO_PARTICLE_SWIMSPLASH_0 = 15,
    GEOSGANO_PARTICLE_SWIMSPLASH_1 = 16
};

enum { GEOSGANO_SPRITE_SMOKE = 0 };

#endif /* OVL_09420_EXTERNS_H */
