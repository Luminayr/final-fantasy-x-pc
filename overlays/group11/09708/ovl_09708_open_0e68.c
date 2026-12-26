/* 09708: the looping particle where Tidus dives, on the water above his bone 3; with it the matrix of the water at a character. */
#include "looping_particle.h"
#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"
#include "macalania_spring_particles.h"
extern float g_dive_surface_y;
extern char g_msg_s1_dive_init[];

struct Chr;
struct Vec4;
extern void Ch_ElemGetPos(struct Chr *chr, int bone, struct Vec4 *in, struct Vec4 *out);

#include "shared/func_01B00D60_09089.inc.c"

int macalania_spring1_dive_init(Slot80 *part)
{
    effect_debug_log(g_msg_s1_dive_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SPRING_PARTICLE_DIVE);
    SetPartPosition(part, 0.0f, 0.0f, 0.0f);
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 0.0354500003f);
    return 1;
}

int macalania_spring1_dive_update(Slot80 *part)
{
    Ch_ElemGetPos(g_tidus_chr, 3, 0, &part->pose.position);
    part->pose.position.y = g_dive_surface_y;
    pppSetMatrix(part);
    sceVu0MulMatrix(&g_pppWorldViewMatrix, &g_pppCameraMatrix, &g_pppWorldMatrix);
    sceVu0MulMatrix(&g_pppWorldScreenMatrix, &g_pppScreenMatrix, &g_pppWorldViewMatrix);
    return RunLoopingPart(part, SPRING_PARTICLE_DIVE);
}
