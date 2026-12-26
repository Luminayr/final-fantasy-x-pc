/* Effect 09710 (event scene, water effects with Tidus and Yuna): starts a ripple of the second part of the scene. The
 * first ripple is a little smaller from frame 945 on. Its place is set elsewhere. */
#include "looping_particle.h"
#include "externs.h"
#include "timed_effect.h"
#include "macalania_spring_particles.h"

extern Slot80 g_s2_ripple_parts[];
extern TtRing g_s2_tt_scene;
extern u8 g_msg_s2_hamon_init[];

int macalania_spring3_s2_ripple_init(Slot80 *part)
{
    int index = part - g_s2_ripple_parts;

    effect_debug_log(g_msg_s2_hamon_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SPRING_PARTICLE_RIPPLE);

    SetPartPosition(part, 0.0f, 0.0f, 0.0f);
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 0.07624399662017822f);

    if (index == 0 && g_s2_tt_scene.frame >= 0x3B1) {
        SetPartScale(part, 0.0609951987862587f);
    }
    return 1;
}
