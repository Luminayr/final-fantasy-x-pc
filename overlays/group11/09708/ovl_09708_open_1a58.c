/* Event scene 09708 (Macalania spring): the first ripple, which follows bone 3 of Yuna on the surface of the water
 * and starts again whenever it has ended. */
#include "looping_particle.h"
#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"
#include "macalania_spring_particles.h"
extern float g_ripple_surface_y;
extern char g_msg_s1_hamon_init[];

int macalania_spring1_ripple_init(Slot80 *part)
{
    effect_debug_log(g_msg_s1_hamon_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SPRING_PARTICLE_RIPPLE);
    SetPartPosition(part, 0.0f, 0.0f, 0.0f);
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 0.100000001f);
    return 1;
}

int macalania_spring1_ripple_update(Slot80 *part)
{
    float surface[4][4];

    lake_build_surface_mtx_bone3(surface, g_yuna_chr, g_ripple_surface_y, part->pose.scale[0]);
    sceVu0CopyMatrix(&g_pppWorldMatrix, surface);
    sceVu0MulMatrix(&g_pppWorldViewMatrix, &g_pppCameraMatrix, &g_pppWorldMatrix);
    sceVu0MulMatrix(&g_pppWorldScreenMatrix, &g_pppScreenMatrix, &g_pppWorldViewMatrix);
    return RunLoopingPart(part, SPRING_PARTICLE_RIPPLE);
}
