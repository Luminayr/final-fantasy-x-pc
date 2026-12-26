#ifndef OVL_09475_EXTERNS_H
#define OVL_09475_EXTERNS_H

/* Shared extern declarations for overlay container 09475. */
#include "p8_api.h"

extern P8PppMgr g_particle_mgr;
struct Oef2Hdr;
extern struct Oef2Hdr g_effect_oef2_data;

/* The particles of the effect, named after the functions that start them. */
enum KozukaParticle {
    KOZUKA_PARTICLE_THROW = 0,   /* at the caster; the name is guessed */
    KOZUKA_PARTICLE_HAND = 1,    /* at the hand that throws; the name is guessed */
    KOZUKA_PARTICLE_IMPACT = 2   /* one for each dagger */
};

enum {
    KOZUKA_MODEL_GLINT = 0x3019,   /* where the caster stands at the start, drawn with a reflection */
    KOZUKA_MODEL_DAGGER = 0x301F   /* three of them */
};

#endif /* OVL_09475_EXTERNS_H */
