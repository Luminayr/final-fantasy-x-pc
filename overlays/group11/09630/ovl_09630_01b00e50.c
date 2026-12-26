/* Effect 09630 (Summon): init. It keeps the colour of the screen, clears a part of the video memory and loads the
 * textures and sounds from the two files of the effect. The scene itself is started later. */
#include "common.h"

#include "ovl_resident.h"
#include "externs.h"
extern int g_ready_sent;
extern struct Oef2Hdr g_sound_oef2_data;


int dark_shiva_summon_effect_init(int effect_id)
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
    op_oef2_set2(&g_sound_oef2_data);
    effect_sound_cue_range(&g_sound_oef2_data, 0, 1000);
    op_oef2_set2(&g_sound_oef2_data);
    effect_sound_stream_cue(&g_sound_oef2_data, 3, 0);
    g_ready_sent = 0;
    return 0;
}
