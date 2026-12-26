/* Effect 09617 (Triumphant Grasp): takes the caster over from the battle and puts him 25 units below the ground. One
 * of two sets of motions fits the motion he has now. */
#include "triumphant_grasp.h"
#include "triumphant_grasp_steps.h"
#include "externs.h"
#include "ovl_resident.h"

extern void triumphant_grasp_caster_motion_task(EgoTaskCall *);

void triumphant_grasp_caster_motion_start(GraspCasterMotion *motion, EgoChr *caster) {
    EgoFloat4 unused; /* DEBT(PADDING): 16 bytes of the stack, nothing uses them */

    ego_task_init(&motion->task, triumphant_grasp_caster_motion_task, motion);
    ego_task_push_back(&g_task_tag, &motion->task);

    ego_vec_init(&motion->position, &g_scene_root);
    ego_chr_get_pos(caster, &motion->position.v);
    motion->ground = motion->position.v.y;
    motion->position.v.w = 1.0f;
    motion->position.v.y += 25.0f;
    ego_ivec_init(&motion->rotation, &g_scene_root);
    ego_chr_get_yaw16(caster, &motion->rotation.v);
    ego_vec_init(&motion->scale, &g_scene_root);
    ego_chr_get_scale(caster, &motion->scale.v);
    ego_std_mat_init(&motion->transform, &g_scene_root, &g_root_mat, &motion->position, &motion->rotation,
                     &motion->scale);
    ego_chr_set_org_mtx(caster, &motion->transform);

    if (MsGetMotionNum(caster->id) == 201) {
        motion->motionSet = 0;
    } else {
        motion->motionSet = 1;
    }
    motion->caster = caster;
    motion->frame = 0;
    motion->state = GRASP_CASTER_MOTION_0;
}
