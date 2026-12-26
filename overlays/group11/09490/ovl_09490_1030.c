#include "common.h"

#include "ovl_resident.h"
#include "p8_api.h"
extern s32 g_effect_id;
extern s32 g_ready_sent;
extern struct Oef2Hdr g_effect_oef2_data;

extern void reels_cue_extra_tex(void);
extern void effect_targets_init_battle_no_arg(s32);

s32 reels_ovl_init(s32 effectKey) {
    g_effect_id = effectKey;
    effect_targets_init_battle_no_arg(effectKey);
    effect_save_screen_color();
    effect_task_pool_init();
    effect_list_pool_init();
    op_vram_clear(0x3400, 0x800);
    reels_cue_extra_tex();
    op_oef2_set2(&g_effect_oef2_data);
    effect_tex_clut_cue_range(&g_effect_oef2_data, 0, 1000);
    effect_sound_cue_range(&g_effect_oef2_data, 0, 1000);
    g_ready_sent = 0;
    return 0;
}
