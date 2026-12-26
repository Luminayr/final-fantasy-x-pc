#ifndef OVERLAYS_TYPES_ELEM3900_H
#define OVERLAYS_TYPES_ELEM3900_H

#include "ffx/particle_slot.h"

/* Particle at a target of the reaper. */
typedef struct {
    int chrId;
    int damageStatus;           /* bit 0 of what MsGetDamageStatus gives; nothing reads it */
    int framesLeft;             /* 35 at the start; 0: over */
    int f0C;                    /* not used */
    float position[4];          /* 0x10 */
    Slot80 part;                /* 0x20 */
} Elem3900;

#endif
