/* Effect 09709 (water around Tidus and Yuna): the ripple of the swimming, on the surface of the water at bone 7 of
 * Tidus. It starts again when it has ended. */
#include "looping_particle.h"
#include "externs.h"
#include "p8_api.h"
#include "macalania_spring_particles.h"

extern float g_swim_surface_y;
extern char g_msg_s1_swim_init[];

struct Chr;

int macalania_spring2_swim_init(Slot80 *part)
{
    effect_debug_log(g_msg_s1_swim_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SPRING_PARTICLE_RIPPLE);
    SetPartPosition(part, 0.0f, 0.0f, 0.0f);
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 0.0900000036f);
    return 1;
}

int macalania_spring2_swim_update(Slot80 *part)
{
    Ch_ElemGetPos(g_tidus_chr, 7, 0, &part->pose.position);
    part->pose.position.y = g_swim_surface_y;
    pppSetMatrix(part);
    sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppCameraMatrix, g_pppWorldMatrix);
    sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
    return RunLoopingPart(part, SPRING_PARTICLE_RIPPLE);
}
