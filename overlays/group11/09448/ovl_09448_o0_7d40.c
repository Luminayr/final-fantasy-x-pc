/* Effect 09448 (Freedom and others): takes the light object of the battle map (EgoBgVal) out and sets the kept
 * colours of the background and the fog again. Compiled without optimization. */
#include "p6_overlay.h"
#include "model_light_fade.h"

#include "ovl_resident.h"
#include "vu0_overlay.h"
typedef struct {
    ModelLight *obj;
} EgoFadeArg;

extern void ego_bg_val_detach(void *);
extern void yiSetFogColor(int *);

void EgoBgVal_restore(register EgoFadeArg *arg)
{
    float one[4] __attribute__((aligned(16)));
    int amb[4] __attribute__((aligned(16)));

    ego_bg_val_detach(arg->obj);
    OVL_ONE_FTOI0(one, arg->obj->originalAmbient, amb);
    yiSetBackColor(arg->obj->originalColor);
    yiSetColorScale(one);
    yiRenderDisable(4);
    yiRenderEnable(1);
    yiSetFogColor(amb);
}
