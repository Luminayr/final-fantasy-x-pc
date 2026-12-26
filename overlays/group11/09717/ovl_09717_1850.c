#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"

extern int g_ready_sent;

int tanker_explosion_init(int effectId)
{
    g_effect_id = effectId;
    effect_save_screen_color();
    effect_task_pool_init();
    effect_list_pool_init();
    op_vram_clear(0x3400, 0x800);
    op_oef2_set2(&g_effect_oef2_data);
    effect_tex_clut_cue_range(&g_effect_oef2_data, 0, 14);
    effect_sound_cue_range(&g_effect_oef2_data, 0, 1000);
    g_ready_sent = 0;
    return 0;
}
