/* 09710: the two looping particles of the float-move that lie on the water at Yuna. */
#include "looping_particle.h"
#include "ovl_resident.h"
#include "p8_api.h"
#include "macalania_spring_particles.h"
extern float g_swim_float_move_y;
extern Slot80 g_floatmove_parts[];
extern int g_effect_frame;
extern struct Chr *g_yuna_chr;
extern char g_msg_s2_floatmove_init[];

extern void chr_get_elem_mtx_normalized(void *, int, void *);
extern void mtx_look_dir(void *, void *);

int macalania_spring3_floatmove_init(Slot80 *part)
{
    effect_debug_log(g_msg_s2_floatmove_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SPRING_PARTICLE_FLOATMOVE);
    if (part - g_floatmove_parts == 0) {
        SetPartPosition(part, 0.0f, 0.0f, 2.0f);
        SetPartScale(part, 0.01253399998f);
    } else {
        SetPartPosition(part, 0.0f, 0.0f, -3.000025988f);
        SetPartScale(part, 0.003748999909f);
    }
    SetPartAngles(part, 0, 0, 0);
    return 1;
}

/* Places the particle on the water: at a bone of Yuna, against the level part of one axis of that bone, moved by the pose of the slot. */
int macalania_spring3_floatmove_update(Slot80 *part)
{
    float world_mtx[4][4];
    float bone_mtx[4][4];
    float scale_mtx[4][4];
    float dir[4];
    float world_pos[4];

    if (part - g_floatmove_parts == 0) {
        chr_get_elem_mtx_normalized(g_yuna_chr, 0x64, bone_mtx);
        sceVu0CopyVector(dir, bone_mtx[1]);
        sceVu0ScaleVectorXYZ(dir, dir, -1.0f);
    } else {
        chr_get_elem_mtx_normalized(g_yuna_chr, 7, bone_mtx);
        sceVu0CopyVector(dir, bone_mtx[0]);
        sceVu0ScaleVectorXYZ(dir, dir, -1.0f);
    }
    dir[1] = 0.0f;
    mtx_look_dir(world_mtx, dir);
    sceVu0CopyVector(world_mtx[3], bone_mtx[3]);
    world_mtx[3][1] = g_swim_float_move_y;
    sceVu0ApplyMatrix(world_pos, world_mtx, &part->pose.position.x);
    sceVu0CopyVector(world_mtx[3], world_pos);
    effect_debug_draw_matrix_axes(world_mtx, 20.0f);
    mtx_make_scale_uniform(scale_mtx, part->pose.scale[0]);
    sceVu0MulMatrix(world_mtx, world_mtx, scale_mtx);
    sceVu0CopyMatrix(&g_pppWorldMatrix, world_mtx);
    sceVu0MulMatrix(&g_pppWorldViewMatrix, &g_pppCameraMatrix, &g_pppWorldMatrix);
    sceVu0MulMatrix(&g_pppWorldScreenMatrix, &g_pppScreenMatrix, &g_pppWorldViewMatrix);
    return RunLoopingPart(part, SPRING_PARTICLE_FLOATMOVE);
}
