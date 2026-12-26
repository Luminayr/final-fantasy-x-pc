/* Effect 09709 (water around Tidus and Yuna): the two ripples, on the surface of the water at bone 3 of Yuna and of
 * Tidus. They start again when they have ended. */
#include "looping_particle.h"

#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"
#include "macalania_spring_particles.h"
extern float g_ripple_yuna_surface_y;
extern float g_ripple_tidus_surface_y;
extern Slot80 g_ripple_parts[];
extern struct Chr *g_yuna_chr;
extern char g_msg_s1_hamon_init[];

void lake_build_surface_mtx_bone(float (*)[4], void *, int, float, float);

int macalania_spring2_ripple_init(Slot80 *part)
{
    effect_debug_log(g_msg_s1_hamon_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SPRING_PARTICLE_RIPPLE);
    SetPartPosition(part, 0.0f, 0.0f, 0.0f);
    SetPartAngles(part, 0, 0, 0);
    if (part - g_ripple_parts == 0) {
        SetPartScale(part, 0.0555990003f);
    } else {
        SetPartScale(part, 0.0588990003f);
    }
    return 1;
}

int macalania_spring2_ripple_update(Slot80 *part)
{
    float world[4][4];

    if (part - g_ripple_parts == 0) {
        lake_build_surface_mtx_bone(world, g_yuna_chr, 3, g_ripple_yuna_surface_y, part->pose.scale[0]);
    } else {
        lake_build_surface_mtx_bone(world, g_tidus_chr, 3, g_ripple_tidus_surface_y, part->pose.scale[0]);
    }
    sceVu0CopyMatrix(g_pppWorldMatrix, world);
    sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppCameraMatrix, g_pppWorldMatrix);
    sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
    return RunLoopingPart(part, SPRING_PARTICLE_RIPPLE);
}
