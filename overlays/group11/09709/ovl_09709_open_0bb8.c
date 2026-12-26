/* Effect 09709 (water around Tidus and Yuna): the matrix for a particle on the surface of the water at a bone of a
 * model, turned as the bone is, but level; and the start of the splash of the hand. */
#include "looping_particle.h"

#include "ovl_resident.h"
#include "p8_api.h"
#include "macalania_spring_particles.h"
extern int g_effect_frame;
extern char g_msg_s1_splash_hand_init[];

void chr_get_elem_mtx_normalized(void *, int, float (*)[4]);
void mtx_look_dir(float (*)[4], float *);

void lake_build_surface_mtx_bone(float (*out)[4], void *chr, int bone, float y, float scale)
{
    float world[4][4];
    float boneMtx[4][4];
    float scaleMtx[4][4];
    float direction[4];

    chr_get_elem_mtx_normalized(chr, bone, boneMtx);
    sceVu0CopyVector(direction, boneMtx[1]);
    direction[1] = 0.0f;
    mtx_look_dir(world, direction);
    sceVu0CopyVector(world[3], boneMtx[3]);
    world[3][1] = y;
    mtx_make_scale_uniform(scaleMtx, scale);
    sceVu0MulMatrix(out, world, scaleMtx);
}

int macalania_spring2_hand_splash_init(Slot80 *part)
{
    effect_debug_log(g_msg_s1_splash_hand_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SPRING_PARTICLE_HAND);
    SetPartPosition(part, 1.90999699f, -0.00999999978f, -4.17999887f);
    SetPartAngles(part, 0, 0x4AA6, 0);
    SetPartScale(part, 0.00545400009f);
    return 1;
}
