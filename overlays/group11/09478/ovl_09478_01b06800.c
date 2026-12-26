/* Effect 09478 (Zanmato): makes the blade, model 0x3018, and puts it into the first place of the target table. It
 * stands in the first pose of the scene; its triangles are copied for drawing. */
#include "vu0.h"
#include "common.h"
#include "ovl_resident.h"
#include "effect_target_table.h"
#include "paired_scene.h"
#include "externs.h"
#include "p8_api.h"
#include "zanmato_particles.h"

extern Scene9478 *g_scene;

extern EffectTargetTable g_targets;

extern void zanmato_capture_blade_mdc(void);

void zanmato_alloc_blade_prop(void)
{
    Scene9478 *work = g_scene;
    EffectTargetTable *targets = &g_targets;
    float (*matrix)[4] = work->scene.transforms[1].m;
    void *chr;

    chr = effect_chr_alloc_with_mgrp(ZANMATO_MODEL_SWORD);
    targets->ids[0] = 0x20;
    targets->handles[0x20] = (uptr)chr;
    Ch_EnClip(chr, 0);
    effect_target_set_org_mtx(0, matrix);
    MMI_COPY_VEC_A3(&work->scene.poses[1].rotation, &work->scene.poses[0].rotation);
    MMI_COPY_VEC_A3(&work->scene.poses[1].position, &work->scene.poses[0].position);
    effect_target_make_scale_rot_mtx(0, matrix, &work->scene.poses[1].rotation);
    zanmato_capture_blade_mdc();
    effect_target_set_hide_effect(0, 1);
}
