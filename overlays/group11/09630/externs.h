#ifndef OVL_09630_EXTERNS_H
#define OVL_09630_EXTERNS_H
#include "p8_api.h"

/* Shared extern declarations for overlay container 09630. */
extern int g_effect_id;
struct Oef2Hdr;
extern struct Oef2Hdr g_effect_oef2_data;

/* The particles of the effect, named after the functions that start them. */
enum ShivaParticle {
    SHIVA_PARTICLE_CLOAK_BURST = 0,  /* three, 45 degrees apart */
    SHIVA_PARTICLE_DESCENT = 2,
    SHIVA_PARTICLE_ICE_PILLAR = 3
};

#endif /* OVL_09630_EXTERNS_H */
