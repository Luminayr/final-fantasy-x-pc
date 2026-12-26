#include "looping_particle.h"
#include "p8_api.h"
#include "macalania_spring_particles.h"
extern float g_rise_splash_y;
extern int g_effect_frame;
struct Chr;
extern struct Chr *g_tidus_chr;
extern char g_msg_s1_splash_rise_init[];

struct Chr;
struct Vec4;

int macalania_spring3_rise_splash_init(Slot80 *part)
{
    effect_debug_log(g_msg_s1_splash_rise_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SPRING_PARTICLE_SPLASH);
    SetPartPosition(part, 0.0f, 0.0f, 0.0f);
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 0.01647759974f);
    Ch_ElemGetPos(g_tidus_chr, 3, 0, &part->pose.position);
    part->pose.position.y = g_rise_splash_y;
    return 1;
}
