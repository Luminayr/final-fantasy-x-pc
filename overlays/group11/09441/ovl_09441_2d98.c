#include "battle_list.h"
#include "scene.h"
#include "p8_api.h"
#include "ovl_resident.h"

extern int g_limit_mode;

void MsEffectChrMotionOut(u8 id);
void MsEffectChrMotionIn(u8 id);

void tornado_burst_free(void)
{
    particle_mgr_free(&g_particle_mgr, &g_scene->objects[3]);
}

int tornado_is_overdrive_miss(void)
{
    return g_limit_mode == 0;
}

void effect_allies_motion_out(void)
{
    int count;
    u8 *list;
    u8 id;
    int i;

    list = MsGetBattleList(BATTLE_LIST_PARTY, &count);
    id = effect_target_get_chr_id(-1);
    for (i = 0; i < count; i++) {
        u8 chr = list[i];
        if (chr != id) {
            MsEffectChrMotionOut(chr);
        }
    }
}

void effect_allies_motion_in(void)
{
    int count;
    u8 *list;
    u8 id;
    int i;

    list = MsGetBattleList(BATTLE_LIST_PARTY, &count);
    id = effect_target_get_chr_id(-1);
    for (i = 0; i < count; i++) {
        u8 chr = list[i];
        if (chr != id) {
            MsEffectChrMotionIn(chr);
        }
    }
}
