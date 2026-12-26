#include "p8_types.h"
#include "p8_api.h"

extern struct Oef2Hdr g_effect_oef2_data;

void wakizashi_hit_vibrate_cb(P8PObj *hit)
{
    effect_vibrate_stream_play(&g_effect_oef2_data, 2, 1);
    hit->on_tick = 0;
}
