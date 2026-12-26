/* Effect 09709 (water around Tidus and Yuna): the light on the ripple, on the surface of the water at bone 0x74 of
 * Tidus. It starts again when it has ended. */
#include "looping_particle.h"

#include "ovl_resident.h"
#include "p8_api.h"
#include "macalania_spring_particles.h"
extern float g_ripple_light_surface_y;
extern int g_effect_frame;
struct Chr;
extern struct Chr *g_tidus_chr;
extern char g_msg_s1_hamonlight_init[];

void lake_build_surface_mtx_bone(float (*)[4], void *, int, float, float);

#include "shared/lake_ripple_light_init.inc.c"

int macalania_spring2_ripple_light_update(Slot80 *part)
{
    float world[4][4];

    lake_build_surface_mtx_bone(world, g_tidus_chr, 0x74, g_ripple_light_surface_y, part->pose.scale[0]);
    sceVu0CopyMatrix(g_pppWorldMatrix, world);
    sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppCameraMatrix, g_pppWorldMatrix);
    sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
    return RunLoopingPart(part, SPRING_PARTICLE_RIPPLE_LIGHT);
}
