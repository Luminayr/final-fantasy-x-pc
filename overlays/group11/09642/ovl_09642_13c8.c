#include "p8_motion.h"
#include "common.h"

#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"
#include "scene.h"
extern P8Motion g_yuna_motion_seq;
extern P8Motion g_caster_motion_seq;

void shiva_summon_short_scene_cleanup(void)
{
    struct Chr *weapon;

    Ch_Dispose(effect_target_get_handle(1));
    effect_chr_dispose_with_mgrp(SHIVA_MODEL_CLOAK);
    effect_target_set_org_mtx(0, 0);
    effect_target_set_org_mtx(-1, 0);
    effect_motion_seq_end(&g_yuna_motion_seq, 0);
    effect_motion_seq_end(&g_caster_motion_seq, 0);
    effect_target_set_visible(0, 1);
    effect_target_set_visible(-1, 1);
    effect_target_set_calc_norm(-1, 0);
    effect_target_set_effect_level(-1, 1);
    effect_set_opponents_visible(1);
    Sg_SetFocus(0, 0);
    Sg_SetFocus(1, 0);
    Sg_Blur(0);
    weapon = effect_target_get_weapon_handle(0, 1);
    if (weapon != 0) {
        Ch_SetHideEffect(weapon, 0);
    }
    effect_camera_free();
}

int shiva_summon_short_scene_cleanup_cb(void)
{
    shiva_summon_short_scene_cleanup();
    return 0;
}
