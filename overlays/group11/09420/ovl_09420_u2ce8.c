/* Event scene 09420 (Geosgano): sets up one of the three particles of the pole, each at its fixed place. */
#include "looping_particle.h"
#include "p8_api.h"
#include "externs.h"

extern Slot80 g_pole_parts[];
extern int g_effect_frame;
extern char g_msg_s3_pole_init[];

void geosgano_pole_init(Slot80 *part)
{
    int index;

    effect_debug_log(g_msg_s3_pole_init, g_effect_frame);
    index = part - g_pole_parts;
    if (index == 0) {
        StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, GEOSGANO_PARTICLE_POLE_0);
        SetPartPosition(part, -189.7202606f, -66.0f, -22.80844879f);
        SetPartAngles(part, 0, 0, 0);
        SetPartScale(part, 0.295498997f);
    } else if (index == 1) {
        StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, GEOSGANO_PARTICLE_POLE_1);
        SetPartPosition(part, -119.7202606f, -42.0f, 26.19155121f);
        SetPartAngles(part, 0, 0, 0);
        SetPartScale(part, 0.5804989934f);
    } else if (index == 2) {
        StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, GEOSGANO_PARTICLE_POLE_2);
        SetPartPosition(part, -175.7202606f, -67.0f, 48.19155121f);
        SetPartAngles(part, 0, 0, 0);
        SetPartScale(part, 0.5804989934f);
    }
}
