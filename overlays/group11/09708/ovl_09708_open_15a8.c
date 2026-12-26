/* Event scene 09708 (Macalania spring): the water that Tidus stirs with his legs, one particle for each leg. It
 * follows the leg on the surface of the water and is turned like it. */
#include "looping_particle.h"
#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"
#include "macalania_spring_particles.h"
extern float g_legmove_surface_y;
extern Slot80 g_legmove_parts[];
extern char g_msg_s1_legmove_init[];

int macalania_spring1_legmove_init(Slot80 *part)
{
    int leg;

    effect_debug_log(g_msg_s1_legmove_init, g_effect_frame);
    leg = part - g_legmove_parts;
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SPRING_PARTICLE_MOVE);
    if (leg == 0) {
        part->pose.position.x = 78.0f;
        part->pose.position.y = 0.0f;
        part->pose.position.z = 7.0f;
        part->pose.position.w = 0.0f;
    } else {
        SetPartPosition(part, 85.0f, 0.0f, 8.0f);
    }
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 0.157597005f);
    return 1;
}

int macalania_spring1_legmove_update(Slot80 *part)
{
    float world[4][4];
    float bone[4][4];
    float scale[4][4];
    float direction[4];

    if (part - g_legmove_parts == 0) {
        chr_get_elem_mtx_normalized(g_tidus_chr, 0xBA, bone);
    } else {
        chr_get_elem_mtx_normalized(g_tidus_chr, 0xBE, bone);
    }
    sceVu0CopyVector(direction, bone[0]);
    direction[1] = 0.0f;
    mtx_look_dir(world, direction);
    sceVu0CopyVector(world[3], bone[3]);
    world[3][1] = g_legmove_surface_y;
    mtx_make_scale_uniform(scale, part->pose.scale[0]);
    sceVu0MulMatrix(world, world, scale);
    sceVu0CopyMatrix(&g_pppWorldMatrix, world);
    sceVu0MulMatrix(&g_pppWorldViewMatrix, &g_pppCameraMatrix, &g_pppWorldMatrix);
    sceVu0MulMatrix(&g_pppWorldScreenMatrix, &g_pppScreenMatrix, &g_pppWorldViewMatrix);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    return _pppRunPart(part, PARTICLE_STEP_CALLBACKS) == 0;
}
