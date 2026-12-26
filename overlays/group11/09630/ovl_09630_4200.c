/* Overlay 09630: Summon of Shiva, the crystal of 20 parts, drawn with a copy of the picture and a reflection that turns. */
#include "three_pass_mesh_state.h"
#include "vu0.h"

#include "ovl_resident.h"
#include "externs.h"
#include "ffx/oef2.h"
#include "p8_api.h"
#include "p8_math.h"
extern P8PppMgr g_particle_mgr;
extern MeshEffect09630 *g_scene_work;

extern void effect_gs_copy_fb_to_vram_d00(void);
extern void mesh_draw_three_pass(void *, void *, void *, s32, s32, s32);

void shiva_summon_crystal_draw_task(P8Task *task) {
    float mtx[16];
    float screen_mtx[16];
    float camera_mtx[16];
    MeshEffect09630 *work = g_scene_work;
    float *yaw = &work->mesh.rotation.vectors.reflection[1];
    float angle;
    s32 i;

    angle = wrapped_angle(*yaw + 0.015707964f);
    *yaw = angle;
    effect_gs_copy_fb_to_vram_d00();

    effect_copy_screen_camera_mtx(screen_mtx, camera_mtx);
    sceVu0UnitMatrix(mtx);
    mtx[10] = 0.002f;
    mtx[5] = 0.002f;
    mtx[0] = 0.002f;
    sceVu0RotMatrix(mtx, mtx, work->mesh.modelRotation);
    MMI_COPY_VEC_A3(&mtx[12], work->mesh.modelPosition);
    sceVu0MulMatrix(mtx, camera_mtx, mtx);
    sceVu0MulMatrix(mtx, screen_mtx, mtx);

    for (i = 0; i < 20; i++) {
        void *model = op_oef2_a_get(&g_effect_oef2_data, OEF2_TABLE_MODELS, i);
        mesh_draw_three_pass(model, mtx, g_scene_work->mesh.uv[i], 0x50, 0x80, 0x20);
    }
}

void dark_shiva_summon_crystal_draw_start(void) {
    float offset[4];
    float rot[4];
    MeshEffect09630 *work = g_scene_work;
    P8Task *task;

    particle_mgr_free(&g_particle_mgr, &work->objects[3]);
    MMI_COPY_VEC_A3(work->mesh.modelRotation, work->poses[0].rotation.f);
    MMI_COPY_VEC_A3(work->mesh.modelPosition, work->poses[0].position.f);
    offset[0] = 0.0f;
    offset[1] = -16.0f;
    offset[2] = -2.0f;
    vec3_add_rotated_offset(work->mesh.modelRotation, work->mesh.modelPosition, offset);

    work->mesh.rotation.vectors.overlay[0] = 0;
    work->mesh.rotation.vectors.overlay[2] = 0;
    work->mesh.rotation.vectors.reflection[0] = -0.75f;
    work->mesh.rotation.vectors.reflection[1] = 1.0f;
    work->mesh.rotation.vectors.overlay[1] = 0.62831855f;
    Sg_SetFocus(0, 0x50000);
    Sg_SetFocus(1, 0x50000);

    if (MsRnd() & 1) {
        float bodyYaw;
        float offsetYaw;
        MMI_COPY_VEC_A3(rot, work->poses[0].rotation.f);
        bodyYaw = wrapped_angle(rot[1] - 1.0995574f);
        rot[1] = bodyYaw;
        effect_target_make_scale_rot_mtx(-1, work->transforms[0].r, rot);
        effect_target_make_scale_rot_mtx(1, work->transforms[1].r, rot);

        offsetYaw = wrapped_angle(work->poses[0].rotation.v.y - HALF_PI);
        rot[1] = offsetYaw;
        offset[0] = 0.0f;
        offset[1] = 0.6f;
        offset[2] = 1.5f;
        vec3_add_rotated_offset(rot, work->poses[0].position.f, offset);
        MMI_COPY_VEC_A3(work->poses[1].position.f, work->poses[0].position.f);
        work->restorePose = 1;
    } else {
        work->restorePose = 0;
    }

    task = effect_task_alloc(shiva_summon_crystal_draw_task);
    effect_task_enqueue(task);
    work->meshTask = task;
}
