/* Effect 09709 (water around Tidus and Yuna): the wave of the swimming, on the surface of the water at bone 7 of
 * Tidus and turned with this bone, but always level. It plays once. */
#include "looping_particle.h"

#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"
#include "macalania_spring_particles.h"
extern float g_swimmove_surface_y;
extern char g_msg_s1_swimmove_init[];

void chr_get_elem_mtx_normalized(void *, int, float (*)[4]);
void mtx_look_dir(float (*)[4], float *);

int macalania_spring2_swimmove_init(Slot80 *part)
{
    effect_debug_log(g_msg_s1_swimmove_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SPRING_PARTICLE_MOVE);
    SetPartPosition(part, 0.0f, 0.0f, 0.0f);
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 0.230594993f);
    return 1;
}

int macalania_spring2_swimmove_update(Slot80 *part)
{
    float world[4][4];
    float boneMtx[4][4];
    float scaleMtx[4][4];
    float direction[4];

    chr_get_elem_mtx_normalized(g_tidus_chr, 7, boneMtx);
    sceVu0CopyVector(direction, boneMtx[0]);
    direction[1] = 0.0f;
    sceVu0ScaleVectorXYZ(direction, direction, -1.0f);
    mtx_look_dir(world, direction);
    sceVu0CopyVector(world[3], boneMtx[3]);
    world[3][1] = g_swimmove_surface_y;
    mtx_make_scale_uniform(scaleMtx, part->pose.scale[0]);
    sceVu0MulMatrix(world, world, scaleMtx);
    sceVu0CopyMatrix(g_pppWorldMatrix, world);
    sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppCameraMatrix, g_pppWorldMatrix);
    sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    return _pppRunPart(part, PARTICLE_STEP_CALLBACKS) == 0;
}
