#include "common.h"
#include "ovl_resident.h"
#include "effect_target_table.h"
#include "p8_api.h"
#include "yojimbo_particles.h"

extern EffectTargetTable g_targets;

void dark_yojimbo_summon_alloc_gate(void)
{
    EffectTargetTable *targets = &g_targets;
    void *gate = effect_chr_alloc_with_mgrp(YOJIMBO_MODEL_GATE);

    targets->handles[0x20] = (uptr)gate;
    targets->ids[1] = 0x20;
    Ch_EnClip(gate, 0);
    targets->count = 2;
    effect_target_set_hide_effect(1, 1);
}
