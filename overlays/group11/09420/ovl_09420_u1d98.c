/* Event scene 09420 (Geosgano): sets up one of four falling rocks, at a fixed place and with a random size. There are
 * three kinds; the fourth rock is of the first kind again. */
#include "looping_particle.h"
#include "random_unit.h"
#include "p8_api.h"
#include "externs.h"

extern Slot80 g_fallrock_parts[];
extern int g_effect_frame;
extern char g_msg_s0_fallrock_init[];

void geosgano_fallrock_init(Slot80 *part)
{
    int index = part - g_fallrock_parts;

    effect_debug_log(g_msg_s0_fallrock_init, g_effect_frame);
    if (index == 0) {
        StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, GEOSGANO_PARTICLE_FALLROCK_0);
        SetPartPosition(part, -37.05632782f, -122.0f, 55.41827393f);
    } else if (index == 1) {
        StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, GEOSGANO_PARTICLE_FALLROCK_1);
        SetPartPosition(part, 52.94366837f, -122.0f, 108.4182739f);
    } else if (index == 2) {
        StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, GEOSGANO_PARTICLE_FALLROCK_2);
        SetPartPosition(part, 44.94366837f, -122.0f, 53.41827393f);
    } else if (index == 3) {
        StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, GEOSGANO_PARTICLE_FALLROCK_0);
        SetPartPosition(part, 39.94366837f, -122.0f, 125.4182739f);
    }
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, RANDOM_UNIT() * 0.03f + 0.07f);
}
