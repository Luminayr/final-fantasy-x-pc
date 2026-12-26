/* Effect 09440 (Banishing Blade): the first call for the effect. It takes over the targets of the command, empties
 * the pools and starts to load the textures and sounds, among them sound stream 5. */
#include "common.h"

#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"
extern int g_ready_sent;

int banishing_blade_effect_init(int effectKey)
{
    g_effect_id = effectKey;
    effect_targets_init_battle(effectKey);
    effect_save_screen_color();
    effect_task_pool_init();
    effect_list_pool_init();
    op_vram_clear(0x3400, 0x800);
    op_oef2_set2(&g_effect_oef2_data);
    effect_tex_clut_cue_range(&g_effect_oef2_data, 0, 0x3E8);
    effect_sound_cue_range(&g_effect_oef2_data, 0, 0x3E8);
    effect_sound_stream_cue(&g_effect_oef2_data, 5, 0);
    g_ready_sent = 0;
    return 0;
}
