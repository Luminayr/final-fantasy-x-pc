/* Overlay 09429: Rainbow and Photon Wings, the main task that waits for the end, and the rays around the targets. */
#include "p8_motion.h"
#include "blur_track.h"
#include "particle_shake.h"
#include "p8_types.h"
#include "vu0.h"

#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"
extern P8Motion g_motion_seq;
extern P8PppMgr g_particle_mgr;
extern u8 *g_ppp_packet_buf;
extern BlurTrack *g_screen_blur;
extern ParticleShake *g_screen_shake;
extern int g_caster_joint_ids[];

void rainbow_main_task(P8Task *task)
{
    int motion_done;
    int particles_done;

    motion_done = effect_motion_seq_update(&g_motion_seq);
    particles_done = particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf);
    if (particles_done == 1 && motion_done == 1 && g_ray_emit_frames_left <= 0 && (g_screen_shake->flags & 0x8000) && (g_screen_blur->flags & 0x8000)) {
        task->arg.value = 3;
        task->top->fn = effect_task_terminate_after_delay;
    }
}

void rainbow_emit_rays_task(P8Task *task)
{
    float ray_mtx[16];
    float base_mtx[16];
    float caster_pos[4];
    float angles[4];
    float center[4];
    float along[4];
    float offset[4];
    int i;
    P8PObj *ray;

    if (g_ray_emit_delay_frames > 0) {
        g_ray_emit_delay_frames--;
        return;
    }
    if (g_ray_emit_frames_left <= 0) {
        return;
    }
    g_ray_emit_frames_left--;
    if (++g_ray_emit_interval_timer < 4) {
        return;
    }
    g_ray_emit_interval_timer = 0;

    effect_targets_get_center_pos(center);
    center[1] = effect_target_get_ground_y(0) - 12.0f;
    along[0] = 0.0f;
    along[1] = 0.0f;
    along[3] = 1.0f;
    effect_target_get_pos(-1, caster_pos, 0);
    caster_pos[1] = center[1];
    vec3_dir_to_pitch_yaw(angles, center, caster_pos);
    sceVu0UnitMatrix(base_mtx);
    base_mtx[10] = 0.5f;
    sceVu0RotMatrixY(base_mtx, base_mtx, angles[1]);

    for (i = 0; i < 3; i++) {
        ray = particle_obj_pool_alloc();
        if (ray == 0) {
            continue;
        }
        along[2] = op_random(58.0f);
        sceVu0UnitMatrix(ray_mtx);
        sceVu0RotMatrixY(ray_mtx, ray_mtx, op_random(3.1415927f));
        sceVu0MulMatrix(ray_mtx, base_mtx, ray_mtx);
        sceVu0ApplyMatrix(offset, ray_mtx, along);
        particle_mgr_start(&g_particle_mgr, ray, RAINBOW_PARTICLE_RAY, 0.2f, 0, 0, 0);
        ray->rot.v.x = op_random(0.17453294f);
        ray->rot.v.y = op_random(6.2831855f);
        ray->rot.v.z = op_random(0.17453294f);
        ray->trans.f[0] = center[0] + offset[0];
        ray->trans.f[1] = center[1] + offset[1];
        ray->trans.f[2] = center[2] + offset[2];
    }
}

void rainbow_attach_bone_cb(P8PObj *obj)
{
    float bone_mtx[16];
    float rot_mtx[16];

    effect_target_get_bone_mtx_unscaled(-1, g_caster_joint_ids[obj->param.chr], bone_mtx);
    sceVu0UnitMatrix(rot_mtx);
    sceVu0RotMatrixZ(rot_mtx, rot_mtx, 1.5707964f);
    sceVu0MulMatrix(obj->basis.matrix[0], bone_mtx, rot_mtx);
    MMI_COPY_VEC_A3(obj->trans.f, &bone_mtx[12]);
}
