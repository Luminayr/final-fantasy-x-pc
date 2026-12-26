#ifndef FFX_MULTI_HIT_H
#define FFX_MULTI_HIT_H

#include "ego_objects.h"
#include "ego_tgts.h"
#include "multi_hit_steps.h"

/* Overdrives that strike several times. The director shares the hits out among the targets and starts
 * them one after another; it uses the first five of the six slots. */

/* One hit with a single particle; MultiHitBurst (09726) adds a second one. */
typedef struct MultiHitStrike {
    EgoTask task;
    u8 pad018[8];
    EgoNdPart part;             /* 0x020 */
    EgoVec position;            /* 0x120 */
    EgoVec scale;               /* 0x150 */
    EgoStdMat transform;        /* 0x180 */
    float time;                 /* 0x2D0 seconds */
    float size;                 /* 0x2D4 */
    int w2D8;                   /* only cleared */
    int state;                  /* 0x2DC */
    EgoChr *target;             /* 0x2E0 */
    EgoSe se;                   /* 0x2E4 */
} MultiHitStrike;


extern void EgoSe_detach_thunk(void *);
extern void EgoSe_free_thunk(void *);

static __inline__ void ego_se_detach_thunk(EgoSe *se)
{
    EgoSe *arg = se;
    EgoSe_detach_thunk(&arg);
}

static __inline__ void ego_se_free_thunk(EgoSe *se)
{
    EgoSe *arg = se;
    EgoSe_free_thunk(&arg);
}

#endif
