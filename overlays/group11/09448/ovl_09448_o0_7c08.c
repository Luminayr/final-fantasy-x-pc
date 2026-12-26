/* Effect 09448 (Freedom and others): constructor of the light of the battle map (EgoBgVal). It keeps the colours of
 * the background and the fog and starts with all factors at 1, so nothing changes yet. Compiled without optimization. */
#include "p6_overlay.h"
#include "model_light_fade.h"

#include "ovl_resident.h"
#include "vu0_overlay.h"
extern void EgoNode_attach(void *);
extern void yiGetBackColor(int *);
extern void yiGetFogColor(int *);

void EgoBgVal_init_base(register ModelLightInit *arg)
{
    ModelLight *light = arg->object;
    int amb[4] __attribute__((aligned(16)));

    EgoNode_attach(arg);
    yiGetBackColor(light->originalColor);
    yiGetFogColor(amb);
    OVL_LIGHT_INIT_ONE_FIRST(amb, light->originalAmbient, light->ambientDelta, light->colorDelta,
                             light->currentAmbient, light->factors, light->currentColor, light->color);
    yiSetColorScale(light->currentColor);
    yiRenderEnable(4);
    light->flags = 1;
    light->endThreshold = 1.0f;
    light->darkThreshold = 0.005f;
    light->progress = 1.0f;
}
