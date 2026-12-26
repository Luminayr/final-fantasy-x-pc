#include "scene.h"
#include "p8_api.h"

extern struct Oef2Hdr g_effect_oef2_data;

void tornado_target_track_pos(P8PObj *pobj)
{
    effect_target_get_pos(pobj->param.chr, pobj->trans.f, 4);
}

void tornado_target_hit_cb(P8PObj *pobj)
{
    effect_apply_damage(pobj->param.chr, 0);
    effect_vibrate_stream_play(&g_effect_oef2_data, 0, 3);
}
