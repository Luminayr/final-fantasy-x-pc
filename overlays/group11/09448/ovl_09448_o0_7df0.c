/* Effect 09448 (Freedom and others): the step of the light of the battle map (EgoBgVal) in every frame. The factors
 * move towards their goal and are applied to the colours of the background and the fog. When the factor is almost 0
 * the map is no longer drawn, and it is drawn again when it gets brighter. Compiled without optimization. */
#include "p6_overlay.h"
#include "model_light_fade.h"

#include "ovl_resident.h"
#include "vu0_overlay.h"
extern void EgoNode_visit(void *);
extern void ego_bg_val_restore(void *);
extern void yiSetFogColor(int *);

void EgoBgVal_visit(register EgoIter *visit)
{
    ModelLight *obj;
    int color[4] __attribute__((aligned(16)));
    int zero;

    EgoNode_visit(visit);
    if ((visit->done & 1) == 0) {
        return;
    }
    obj = (ModelLight *)visit->cur;
    if ((obj->flags & 1) != 0) {
        OVL_APPROACH_2(obj->currentColor, obj->color, &obj->rate, obj->currentAmbient, obj->factors);
    } else {
        obj->progress += obj->rate;
        if (obj->progress >= 1.0f) {
            obj->progress = 1.0f;
            OVL_COPY_VEC_2_NR(obj->currentColor, obj->color, obj->currentAmbient, obj->factors);
        } else {
            OVL_STEP_2(obj->currentColor, obj->colorDelta, &obj->rate, obj->currentAmbient, obj->ambientDelta);
        }
    }
    yiSetColorScale(obj->currentColor);
    color[0] = (int)((float)obj->originalColor[0] * obj->currentColor[0]);
    color[1] = (int)((float)obj->originalColor[1] * obj->currentColor[1]);
    color[2] = (int)((float)obj->originalColor[2] * obj->currentColor[2]);
    color[3] = (int)((float)obj->originalColor[3] * obj->currentColor[3]);
    yiSetBackColor(color);
    OVL_MUL_FTOI0_DST_FIRST(color, obj->currentAmbient, obj->originalAmbient);
    yiSetFogColor(color);
    if ((obj->flags & 2) != 0) {
        if (obj->currentColor[0] < obj->darkThreshold &&
            obj->currentColor[1] < obj->darkThreshold &&
            obj->currentColor[2] < obj->darkThreshold) {
            yiRenderDisable(1);
            obj->flags &= ~2;
        }
    } else {
        if (obj->currentColor[0] >= obj->darkThreshold &&
            obj->currentColor[1] >= obj->darkThreshold &&
            obj->currentColor[2] >= obj->darkThreshold) {
            yiRenderEnable(1);
            obj->flags |= 2;
        }
    }
    if ((obj->flags & 4) != 0) {
        if (obj->progress >= obj->endThreshold) {
            ego_bg_val_restore(obj);
        }
    }
    zero = 0;
}
