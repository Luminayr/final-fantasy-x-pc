#ifndef FFX_LOAD_SOUND_CUE_H
#define FFX_LOAD_SOUND_CUE_H

#include "ffx/oef2.h"

struct Oef2Hdr;
extern void *op_oef2_a_get(struct Oef2Hdr *base, int type, int index);

/* Finds a sound of the effect file. */
static __inline__ void load_se(Oef2SoundCue **dst, struct Oef2Hdr *res, int idx)
{
    *dst = op_oef2_a_get(res, OEF2_TABLE_SOUNDS, idx);
}

#endif
