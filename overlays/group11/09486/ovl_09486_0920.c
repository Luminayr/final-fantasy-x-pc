/* The same in 83 overlays (units.json lists them), here for 09486 (Demi Fury): the first call for the effect. It
 * takes over the targets of the command, empties the pools and starts to load the textures and sounds. */
#include "ovl_resident.h"
#include "p8_api.h"

extern int g_effect_id;
extern int g_ready_sent;
extern struct Oef2Hdr g_effect_oef2_data;

int effect_ovl_init(int effect_id)
{
    g_effect_id = effect_id;
    effect_targets_init_battle(effect_id);
    effect_save_screen_color();
    effect_task_pool_init();
    effect_list_pool_init();
    op_vram_clear(0x3400, 0x800);
    op_oef2_set2(&g_effect_oef2_data);
    effect_tex_clut_cue_range(&g_effect_oef2_data, 0, 1000);
    effect_sound_cue_range(&g_effect_oef2_data, 0, 1000);
    g_ready_sent = 0;
    return 0;
}
