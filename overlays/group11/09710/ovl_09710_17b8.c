/* Effect 09710 (event, Macalania Spring): the ripples round Yuna (slot 0) and Tidus (slot 1), first set. */
#include "looping_particle.h"
#include "ovl_resident.h"
#include "externs.h"
#include "macalania_spring_particles.h"
extern Slot80 g_s1_ripple_parts[];

extern void lake_build_surface_mtx_bone3(void *, void *, float, float);

int macalania_spring3_s1_ripple_update(Slot80 *part)
{
    float world[4][4];

    if (part - g_s1_ripple_parts == 0) {
        lake_build_surface_mtx_bone3(world, g_yuna_chr, g_yuna_ripple_y, part->pose.scale[0]);
        sceVu0CopyMatrix(&g_pppWorldMatrix, world);
    } else {
        lake_build_surface_mtx_bone3(world, g_tidus_chr, g_tidus_ripple_y, part->pose.scale[0]);
        sceVu0CopyMatrix(&g_pppWorldMatrix, world);
    }
    sceVu0MulMatrix(&g_pppWorldViewMatrix, &g_pppCameraMatrix, &g_pppWorldMatrix);
    sceVu0MulMatrix(&g_pppWorldScreenMatrix, &g_pppScreenMatrix, &g_pppWorldViewMatrix);
    return RunLoopingPart(part, SPRING_PARTICLE_RIPPLE);
}
