#include "common.h"
#include "ovl_resident.h"
#include "p8_types.h"
#include "p8_api.h"
#include "yojimbo_particles.h"

extern P8Targets g_targets;

void yojimbo_summon_load_gate(void)
{
    effect_chr_load_start(YOJIMBO_MODEL_GATE);
}

void yojimbo_summon_alloc_gate(void)
{
    P8Targets *targets = &g_targets;
    void *chr = effect_chr_alloc_with_mgrp(YOJIMBO_MODEL_GATE);

    targets->handles[0x20] = (uptr)chr;
    targets->ids[2] = 0x20;
    Ch_EnClip(chr, 0);
    targets->count = 3;
    effect_target_set_hide_effect(2, 1);
}
