#include "effect_target_table.h"
#include "paired_scene.h"
#include "ovl_resident.h"
#include "p8_api.h"
#include "zanmato_particles.h"

extern u8 g_work_mem[];
extern EffectTargetTable g_targets;
extern Scene9654 *g_scene;

extern s32 zanmato_target_can_slice(s32 idx);

/* The mode of the scene is 1 only if every target can be sliced. */
void zanmato_short_load_props_check_slice(void)
{
    s32 can_slice = 1;
    s32 cannot_slice = 0;
    s32 i;
    u8 *base;
    Scene9654 *scene;

    effect_chr_load_start(ZANMATO_MODEL_SWORD);

    base = g_work_mem;
    scene = (Scene9654 *)(base + 0x22FD00);
    g_scene = scene;

    for (i = 0; i < g_targets.count; i++) {
        if (zanmato_target_can_slice(i) == 0) {
            can_slice = 0;
            cannot_slice = 1;
            break;
        }
    }
    scene->mode = can_slice;
    MsEffectSetCameraBuf(0, cannot_slice);
}
