/* Event scene 09708 (Macalania spring): the second ripples, one at Tidus and one at Yuna. They follow bone 3 of the two
 * on the surface of the water. The one at Tidus fades out from frame 2961 of the scene on. */
#include "timed_effect.h"
#include "looping_particle.h"
#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"
#include "macalania_spring_particles.h"
extern TtRing g_tt_scene;
extern float g_ripple2_tidus_surface_y;
extern float g_ripple2_yuna_surface_y;
extern Slot80 g_ripple2_parts[];
extern char g_msg_s1_hamon2_init[];

int macalania_spring1_ripple2_init(Slot80 *part)
{
    effect_debug_log(g_msg_s1_hamon2_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SPRING_PARTICLE_RIPPLE);
    SetPartPosition(part, 0.0f, 0.0f, 0.0f);
    SetPartAngles(part, 0, 0, 0);
    if (part - g_ripple2_parts == 0) {
        SetPartScale(part, 0.0762439966f);
    } else {
        SetPartScale(part, 0.0494199991f);
    }
    return 1;
}

int macalania_spring1_ripple2_update(Slot80 *part)
{
    float surface[4][4];

    if (part - g_ripple2_parts == 0) {
        lake_build_surface_mtx_bone3(surface, g_tidus_chr, g_ripple2_tidus_surface_y, part->pose.scale[0]);
        if (g_tt_scene.frame >= 0xB91) {
            if (FadeParticleAlpha(part, 0x199) <= 0) {
                return 0;
            }
        }
    } else {
        lake_build_surface_mtx_bone3(surface, g_yuna_chr, g_ripple2_yuna_surface_y, part->pose.scale[0]);
    }
    sceVu0CopyMatrix(&g_pppWorldMatrix, surface);
    sceVu0MulMatrix(&g_pppWorldViewMatrix, &g_pppCameraMatrix, &g_pppWorldMatrix);
    sceVu0MulMatrix(&g_pppWorldScreenMatrix, &g_pppScreenMatrix, &g_pppWorldViewMatrix);
    return RunLoopingPart(part, SPRING_PARTICLE_RIPPLE);
}
