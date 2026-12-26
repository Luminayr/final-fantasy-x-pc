#include "common.h"
#include "ovl_resident.h"
#include "effect_target_table.h"
#include "p8_api.h"
#include "scene.h"

extern EffectTargetTable g_targets;

int shiva_summon_short_alloc_cloak(void)
{
    EffectTargetTable *targets = &g_targets;
    void *cloak;
    int result;

    cloak = effect_chr_alloc_with_mgrp(SHIVA_MODEL_CLOAK);
    targets->handles[0x20] = (uptr)cloak;
    targets->ids[1] = 0x20;
    result = Ch_EnClip(cloak, 0);
    targets->count = 2;
    return result;
}
