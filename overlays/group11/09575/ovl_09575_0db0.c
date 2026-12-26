#include "particle_step.h"
#include "particle_runtime.h"
#include "ovl_resident.h"
#include "particle_slot_pose.h"
#include "ovl_globals.h"
#include "p8_api.h"
typedef float sceVu0FMATRIX[4][4];
typedef float sceVu0FVECTOR[4];

extern float g_hit_part_scale;
extern HeapMgr g_particle_heap_mgr;
extern struct Chr *g_target_chr;
extern int g_death_inflicted;
extern float g_hit_pos[4];

extern void effect_debug_draw_matrix_axes(void *, float);

int blaster_hit_part_update(Slot80 *part)
{
    sceVu0FMATRIX worldMatrix;
    sceVu0FMATRIX scaleMatrix;
    /* DEBT(PADDING): not used; the twin in 09574 reads the hit position into it, here the start did that */
    sceVu0FVECTOR hitPos;

    if (g_death_inflicted == 0) {
        return 0;
    }
    SetPartScale(part, g_hit_part_scale);
    Ch_GetRootGlobalMatrix(g_target_chr, worldMatrix);
    mtx_make_scale_uniform(scaleMatrix, 1000.0f);
    sceVu0MulMatrix(worldMatrix, worldMatrix, scaleMatrix);
    sceVu0CopyVector(worldMatrix[3], g_hit_pos);
    effect_debug_draw_matrix_axes(worldMatrix, 10.0f);
    mtx_make_scale_uniform(scaleMatrix, g_hit_part_scale);
    sceVu0MulMatrix(worldMatrix, worldMatrix, scaleMatrix);
    sceVu0CopyMatrix(g_pppWorldMatrix, worldMatrix);
    sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppCameraMatrix, g_pppWorldMatrix);
    sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
    SelectParticleHeap(&g_particle_heap_mgr);
    return _pppRunPart(part, PARTICLE_STEP_CALLBACKS) == 0;
}
