/* Effect 09478 (Zanmato): starts to load the prop, model 0x110D, or the blade 0x3018 if the caster has model 0x3008.
 * Then it looks whether all targets can be cut. One that cannot is enough for the other version of the scene, and the
 * camera script is told so. */
#include "effect_target_table.h"
#include "paired_scene.h"
#include "ovl_resident.h"
#include "p8_api.h"
#include "zanmato_particles.h"

extern u8 g_work_mem[];
extern EffectTargetTable g_targets;
extern Scene9478 *g_scene;

extern s32 zanmato_target_can_slice(s32 idx);

void zanmato_load_props_check_slice(void)
{
    s32 id = 0x110D;
    s32 can_slice = 1;
    s32 cannot_slice = 0;
    s32 i;
    u8 *base;
    Scene9478 *scene;

    if (effect_target_get_model_id(-1) == 0x3008) {
        id = ZANMATO_MODEL_SWORD;
    }
    effect_chr_load_start(id);

    base = g_work_mem;
    scene = (Scene9478 *)(base + 0x22FD00);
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
    scene->resourceId = id;
}
