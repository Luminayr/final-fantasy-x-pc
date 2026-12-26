/* Blitz Ace (09437, 09494): loads the partner, if there is one, and the ball as targets of the scene and binds the
 * ball to the partner. The includer has included its scene.h, with BlitzAceWork, and defines DEFAULT_BALL_BONE, the
 * element that holds the ball for every partner but number 6. */
#include "effect_target_table.h"

extern EffectTargetTable g_targets;

extern void *effect_chr_alloc_with_mgrp(int);
extern int Ch_EnClip(struct Chr *, int);
extern void Ch_BindToElem(struct Chr *, struct Chr *, int);

void blitz_ace_bind_ball_props(void)
{
    BlitzAceWork *work = g_scene_work;
    EffectTargetTable *targets = &g_targets;
    struct Chr *partner = 0;
    struct Chr *prop;

    if (work->partnerModel != -1) {
        prop = effect_chr_alloc_with_mgrp(work->partnerModel);
        targets->ids[2] = 0x21;
        targets->handles[0x21] = (uptr)prop;
        Ch_EnClip(prop, 0);
        partner = prop;
        targets->count++;
    }
    prop = effect_chr_alloc_with_mgrp(0x4029);
    targets->ids[1] = 0x20;
    targets->handles[0x20] = (uptr)prop;
    Ch_EnClip(prop, 0);
    targets->count++;
    if (partner != 0) {
        Ch_BindToElem(prop, partner, (work->partner == 6) ? 4 : DEFAULT_BALL_BONE);
    }
}
