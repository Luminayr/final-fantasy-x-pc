/* Effect 09617 (Triumphant Grasp): takes the target over from the battle, for the hand of the caster to grab it. */
#include "triumphant_grasp.h"
#include "triumphant_grasp_steps.h"
#include "ovl_resident.h"
#include "externs.h"

extern void triumphant_grasp_grab_task(EgoTaskCall *);

void triumphant_grasp_grab_start(GraspGrab *grab, EgoChr *target, EgoChr *caster, EgoBoneMat *hand) {
    EgoFloat4 matrix[4];
    EgoFloat4 offset;

    ego_task_init(&grab->task, triumphant_grasp_grab_task, grab);
    ego_task_push_back(&g_task_tag, &grab->task);

    ego_vec_init(&grab->targetScale, &g_scene_root);
    ego_chr_get_scale(target, &grab->targetScale.v);
    ego_ivec_init(&grab->rotation, &g_scene_root);
    ego_chr_get_yaw16(target, &grab->rotation.v);
    ego_mov_mat_init_scaled(&grab->matrix, &g_scene_root, &g_root_mat, &grab->rotation, &grab->targetScale, target);
    grab->matrix.base.order = 1;

    ego_chr_get_root_mtx(caster, matrix);
    offset.x = 500.0f;
    offset.y = -2000.0f;
    offset.z = -16200.001f;
    offset.w = 1.0f;
    sceVu0ApplyMatrix(&grab->matrix.position, matrix, &offset);
    grab->matrix.position.y += 25.0f;
    ego_chr_set_org_mtx(target, &grab->matrix.base);

    grab->hand = hand;
    grab->caster = caster;
    grab->target = target;
    grab->w28 = 0;
    grab->frame = 0;
    grab->state = GRASP_GRAB_START;
}
