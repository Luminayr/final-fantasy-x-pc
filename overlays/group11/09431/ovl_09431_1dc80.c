#include "total_annihilation.h"
#include "ovl_resident.h"

void total_annihilation_dual_laser_start(DualLaser *laser, EgoChr *caster, EgoFloat4 *position, EgoShake *shake,
                                         EgoTgts *targets)
{
    ego_task_init(&laser->task, total_annihilation_dual_laser_task, laser);
    ego_task_push_back(&g_task_tag, &laser->task);

    ego_vec_init(&laser->position, &g_scene_root);
    sceVu0CopyVector(&laser->position.v, position);
    ego_ivec_init(&laser->rotation, &g_scene_root);
    ego_chr_get_yaw16(caster, &laser->rotation.v);
    ego_std_mat_init(&laser->mat, &g_scene_root, &g_root_mat, &laser->position, &laser->rotation, &g_ego_unit_scale);

    ego_ivec_init(&laser->turn, &g_scene_root);
    laser->turn.v.x = 0;
    laser->turn.v.y = 0x4000;
    laser->turn.v.z = 0;
    ego_bone_mat_init(&laser->bone, &g_scene_root, &g_root_pos, &laser->turn, &g_ego_unit_scale);
    laser->bone.bone = 111;
    laser->bone.chr = caster->chr;

    total_annihilation_laser_start(&laser->lasers[0], &laser->mat, &laser->bone);
    laser->lasers[0].emitter.position.x = -60.0f;
    laser->lasers[0].emitter.position.y = 0.0f;
    laser->lasers[0].emitter.position.z = 30.0f;
    laser->lasers[0].emitter.velocity.x = 20.0f;
    laser->lasers[0].arc.origin.translation[0] = 9.5f;
    laser->lasers[0].arc.origin.translation[1] = 1.0f;
    laser->lasers[0].arc.origin.translation[2] = -10.5f;
    total_annihilation_laser_start(&laser->lasers[1], &laser->mat, &laser->bone);
    laser->lasers[1].emitter.position.x = -60.0f;
    laser->lasers[1].emitter.position.y = 0.0f;
    laser->lasers[1].emitter.position.z = -30.0f;
    laser->lasers[1].emitter.velocity.x = 20.0f;
    laser->lasers[1].arc.origin.translation[0] = -9.5f;
    laser->lasers[1].arc.origin.translation[1] = 1.0f;
    laser->lasers[1].arc.origin.translation[2] = -10.5f;
    laser->targets = targets;
    laser->shake = shake;
    laser->state = ANNIHILATION_BURSTS_WAIT_LASERS;
}
