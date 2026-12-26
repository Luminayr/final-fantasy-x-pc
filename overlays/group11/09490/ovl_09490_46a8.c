/* The same in 24 overlays (units.json lists them), here for 09490 (Power Shot): keeps a particle at the anchor point
 * of the effect, which effect_get_anchor_pos gives. */
#include "p8_types.h"

extern void effect_get_anchor_pos(float *);

void effect_anchor_sync_pobj_pos(P8PObj *particle) {
    effect_get_anchor_pos(particle->trans.f);
}
