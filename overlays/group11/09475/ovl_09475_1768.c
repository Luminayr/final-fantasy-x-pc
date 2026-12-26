#include "common.h"
#include "ovl_resident.h"
#include "p8_api.h"
#include "externs.h"

void kozuka_dispose_props(void)
{
    Ch_Dispose(effect_target_get_handle(1));
    Ch_Dispose(effect_target_get_handle(2));
    Ch_Dispose(effect_target_get_handle(3));
    Ch_Dispose(effect_target_get_handle(4));
    effect_chr_dispose_with_mgrp(KOZUKA_MODEL_GLINT);
    effect_chr_dispose_with_mgrp(KOZUKA_MODEL_DAGGER);
}
