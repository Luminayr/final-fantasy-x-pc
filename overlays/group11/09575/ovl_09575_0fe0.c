#include "particle_step.h"
#include "particle_runtime.h"
#include "ovl_resident.h"
#include "ovl_globals.h"
#include "p8_api.h"
typedef float sceVu0FMATRIX[4][4];
typedef float sceVu0FVECTOR[4];

extern float g_beam_scale;
extern float g_motion_177_beam_offset_z;
extern float g_motion_177_beam_offset_y;
extern float g_motion_185_beam_offset_z;
extern float g_motion_185_beam_offset_y;
extern HeapMgr g_particle_heap_mgr;
extern struct Chr *g_caster_chr;
extern int g_caster_motion_variant;

int blaster_beam_part_update(Slot80 *part)
{
    sceVu0FMATRIX worldMatrix;
    sceVu0FMATRIX scaleMatrix;
    sceVu0FVECTOR beam_offset;
    sceVu0FVECTOR beam_pos;

    Ch_GetRootGlobalMatrix(g_caster_chr, worldMatrix);
    mtx_make_scale_uniform(scaleMatrix, 1000.0f);
    sceVu0MulMatrix(worldMatrix, worldMatrix, scaleMatrix);
    effect_debug_draw_matrix_axes(worldMatrix, 50.0f);
    if (g_caster_motion_variant == 0) {
        beam_offset[0] = 0.0f;
        beam_offset[1] = g_motion_177_beam_offset_y;
        beam_offset[2] = g_motion_177_beam_offset_z;
        beam_offset[3] = 1.0f;
    } else {
        beam_offset[0] = 0.0f;
        beam_offset[1] = g_motion_185_beam_offset_y;
        beam_offset[2] = g_motion_185_beam_offset_z;
        beam_offset[3] = 1.0f;
    }
    sceVu0ApplyMatrix(beam_pos, worldMatrix, beam_offset);
    sceVu0CopyVector(worldMatrix[3], beam_pos);
    mtx_make_scale_uniform(scaleMatrix, g_beam_scale);
    sceVu0MulMatrix(worldMatrix, worldMatrix, scaleMatrix);
    sceVu0CopyMatrix(g_pppWorldMatrix, worldMatrix);
    effect_debug_draw_matrix_axes(g_pppWorldMatrix, 20.0f);
    part->pose.scale[0] = g_beam_scale;
    part->pose.scale[1] = g_beam_scale;
    part->pose.scale[2] = g_beam_scale;
    part->pose.scale[3] = 1.0f;
    sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppCameraMatrix, g_pppWorldMatrix);
    sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
    SelectParticleHeap(&g_particle_heap_mgr);
    return _pppRunPart(part, PARTICLE_STEP_CALLBACKS) == 0;
}
