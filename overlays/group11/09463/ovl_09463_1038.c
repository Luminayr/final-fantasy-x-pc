/* Effect 09463 (Self-Destruct): the vibration of the controller, once in the first frame of the explosion. */
#include "p8_types.h"
#include "p8_api.h"

extern struct Oef2Hdr g_effect_oef2_data;

void bomb_self_destruct_vibrate_cb(P8PObj *particle)
{
    effect_vibrate_stream_play(&g_effect_oef2_data, 1, 0);
    particle->on_tick = 0;
}
