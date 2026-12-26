#include "looping_particle.h"
#include "p8_api.h"
#include "externs.h"

extern Slot80 g_s2_ripple_parts[];
extern int g_effect_frame;
extern char g_msg_s2_hamon_init[];

void geosgano_escape_s2_ripple_init(Slot80 *part)
{
    int index;

    effect_debug_log(g_msg_s2_hamon_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, ESCAPE_PARTICLE_RIPPLE_S2);
    index = part - g_s2_ripple_parts;
    if (index == 0) {
        SetPartPosition(part, 12.0f, -11.5f, 34.0f);
        SetPartAngles(part, 0, 0, 0);
        SetPartScale(part, 0.06849700212f);
    } else if (index == 1) {
        SetPartPosition(part, -9.0f, -12.5f, -26.0f);
        SetPartAngles(part, 0, 0, 0);
        SetPartScale(part, 0.06849700212f);
    }
}
