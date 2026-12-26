/* Effect 09616 (Mighty Guard): lets the pad vibrate once for a particle. */
#include "p8_api.h"

extern unsigned char g_effect_oef2_data[];

void mighty_guard_vibrate_cb(P8PObj *particle)
{
    effect_vibrate_stream_play(g_effect_oef2_data, 0, 0);
    particle->on_tick = 0;
}
