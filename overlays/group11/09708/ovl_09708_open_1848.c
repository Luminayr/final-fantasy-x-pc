#include "looping_particle.h"
#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"
#include "macalania_spring_particles.h"

extern float g_leg_surface_y;
extern Slot80 g_leg_parts[];
extern char g_msg_s1_leg_init[];

struct Chr;
struct Vec4;

int macalania_spring1_leg_init(Slot80 *part)
{
    effect_debug_log(g_msg_s1_leg_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SPRING_PARTICLE_LIMB_RIPPLE);
    SetPartPosition(part, 0.0f, 0.0f, 0.0f);
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 0.127597004f);
    return 1;
}

int macalania_spring1_leg_update(Slot80 *part)
{
    if (part - g_leg_parts == 0) {
        Ch_ElemGetPos(g_tidus_chr, 0xBA, 0, &part->pose.position);
        part->pose.position.y = g_leg_surface_y;
    } else {
        Ch_ElemGetPos(g_tidus_chr, 0xBE, 0, &part->pose.position);
        part->pose.position.y = g_leg_surface_y;
    }
    pppSetMatrix(part);
    sceVu0MulMatrix(&g_pppWorldViewMatrix, &g_pppCameraMatrix, &g_pppWorldMatrix);
    sceVu0MulMatrix(&g_pppWorldScreenMatrix, &g_pppScreenMatrix, &g_pppWorldViewMatrix);
    return RunLoopingPart(part, SPRING_PARTICLE_LIMB_RIPPLE);
}
