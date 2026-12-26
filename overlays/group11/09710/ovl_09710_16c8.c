/* Effect 09710 (event scene, water effects with Tidus and Yuna): starts a ripple of the first part of the scene. The
 * first ripple is a little smaller from frame 1045 on. Its place is set elsewhere. */
#include "looping_particle.h"
#include "externs.h"
#include "timed_effect.h"
#include "macalania_spring_particles.h"

extern Slot80 g_s1_ripple_parts[];
extern TtRing g_s1_tt_scene;
extern u8 g_msg_s1_hamon_init[];

int macalania_spring3_s1_ripple_init(Slot80 *part)
{
    int index;

    effect_debug_log(g_msg_s1_hamon_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SPRING_PARTICLE_RIPPLE);

    SetPartPosition(part, 0.0f, 0.0f, 0.0f);
    SetPartAngles(part, 0, 0, 0);
    part->pose.scale[2] = part->pose.scale[1] = part->pose.scale[0] = 0.07f;
    index = part - g_s1_ripple_parts;
    part->pose.scale[3] = 1.0f;

    if (index == 0 && g_s1_tt_scene.frame >= 0x415) {
        SetPartScale(part, 0.056f);
    }
    return 1;
}
