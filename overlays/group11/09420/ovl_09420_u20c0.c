/* Event scene 09420 (Geosgano): sets up the two particles of the lake, each at its fixed place. */
#include "looping_particle.h"
#include "p8_api.h"
#include "externs.h"

extern Slot80 g_lake_parts[];
extern int g_effect_frame;
extern char g_msg_s0_lake_init[];

int geosgano_lake_init(Slot80 *part)
{
    int index = part - g_lake_parts;

    effect_debug_log(g_msg_s0_lake_init, g_effect_frame);
    if (index == 0) {
        StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, GEOSGANO_PARTICLE_LAKE_0);
        SetPartPosition(part, -29.72026062f, -164.0f, 20.19155121f);
        SetPartAngles(part, 0, 0, 0);
        SetPartScale(part, 0.1564950049f);
    } else if (index == 1) {
        StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, GEOSGANO_PARTICLE_LAKE_1);
        SetPartPosition(part, -1.720260978f, -122.0f, 44.19155121f);
        SetPartAngles(part, 0, 0x5000, 0);
        SetPartScale(part, 0.1014939994f);
    }
    return 1;
}
