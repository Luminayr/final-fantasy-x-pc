/* Effect 09709 (water around Tidus and Yuna): starts the splash at the head of Tidus (bone 0x74), on the surface of
 * the water. */
#include "looping_particle.h"
#include "externs.h"
#include "p8_api.h"
#include "macalania_spring_particles.h"

extern float g_head_splash_surface_y;
extern char g_msg_s1_splash_head_init[];

struct Chr;

int macalania_spring2_head_splash_init(Slot80 *part)
{
    effect_debug_log(g_msg_s1_splash_head_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SPRING_PARTICLE_SPLASH);
    SetPartPosition(part, 0.0f, 0.0f, 0.0f);
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 0.0105969999f);
    Ch_ElemGetPos(g_tidus_chr, 0x74, 0, &part->pose.position);
    part->pose.position.y = g_head_splash_surface_y;
    return 1;
}
