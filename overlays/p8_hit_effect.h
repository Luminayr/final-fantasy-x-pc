#ifndef FFX_P8_HIT_EFFECT_H
#define FFX_P8_HIT_EFFECT_H

#include "p8_effects.h"

/* The sound of one hit, in 0x40 bytes of the heap of the overlay or of its scene. */
typedef struct {
    P8SoundSequence sound;
    u8 pad34[0xC];
} P8HitSound;

#endif
