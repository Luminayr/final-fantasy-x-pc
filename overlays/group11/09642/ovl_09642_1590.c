/* Overlay 09642: unused summon of Shiva, the burst at the cloak (target 1): three emitters at one place, one straight
 * and two turned and tilted by 45 degrees to the sides, a flash and a zoom blur. */
#include "scene.h"

#include "vector_ops.h"
#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"
#include "p8_math.h"

extern P8PppMgr g_particle_mgr;
extern Scene9642 *g_scene_work;

void shiva_summon_short_cloak_burst_start(void)
{
    Scene9642 *work = g_scene_work;
    P8PObj *emitter;
    float yaw;

    emitter = &work->objects[4];
    particle_mgr_start(&g_particle_mgr, emitter, SHIVA_PARTICLE_CLOAK_BURST, 0.00069999998f, 0, 0, 0);
    copy_vec4_a3(&emitter->trans.v, &work->emissionPosition.v);
    emitter->rot.v.y = work->heading;
    emitter->trans.v.y -= 15.0f;

    emitter = &work->objects[5];
    particle_mgr_start(&g_particle_mgr, emitter, SHIVA_PARTICLE_CLOAK_BURST, 0.000525f, 0, 0, 0);
    copy_vec4_a3(&emitter->trans.v, &work->emissionPosition.v);
    {
        float angle = wrapped_angle(work->heading + 0.785398185f);
        emitter->rot.v.y = angle;
    }
    emitter->rot.v.z = 0.785398185f;
    emitter->trans.v.y -= 15.0f;
    emitter->offset.v.x = 15.0f;

    emitter++;
    particle_mgr_start(&g_particle_mgr, emitter, SHIVA_PARTICLE_CLOAK_BURST, 0.00034999999f, 0, 0, 0);
    copy_vec4_a3(&emitter->trans.v, &work->emissionPosition.v);
    yaw = wrapped_angle(work->heading + -0.785398185f);
    emitter->rot.v.y = yaw;
    emitter->rot.v.z = -0.785398185f;
    emitter->trans.v.y -= 15.0f;
    emitter->offset.v.x = -15.0f;

    copy_vec4_a3(&work->poses[1].position.v, &work->standPosition.v);
    /* target 1 gets a matrix of its own, for now with turn and place of pose 1 */
    effect_target_set_org_mtx(1, work->transforms[2].r);
    copy_vec4_a3(&work->poses[2].rotation.v, &work->poses[1].rotation.v);
    copy_vec4_a3(&work->poses[2].position.v, &work->poses[1].position.v);
    effect_target_make_scale_rot_mtx(1, work->transforms[2].r, &work->poses[2].rotation.v);
    copy_vec4_a3(&work->transforms[2].r[3].v, &work->poses[2].position.v);
    effect_target_set_calc_norm(1, 1);

    {
        /* a white flash of 24 frames and a zoom blur of 50 */
        ColorTrack *flash = &work->flash;
        flash->start[2] = 0x80;
        flash->start[1] = 0x80;
        flash->start[0] = 0x80;
        flash->start[3] = 0x80;
        flash->end[0] = 0x80;
        flash->end[1] = 0x80;
        flash->end[2] = 0x80;
        flash->blend = 0x48;
        flash->end[3] = 0;
        flash->delay = 0;
        flash->fix = 0;
        effect_color_flash_start(flash, 0x18);
    }

    {
        Burst *burst = &work->burst;
        burst->color[0] = 0x80;
        burst->color[1] = 0x80;
        burst->color[2] = 0x80;
        burst->color[3] = 0x30;
        burst->mode = 4;
        burst->scale = 0.05f;
        burst->phase = 0;
        burst->timer = 0;
        burst->start = 0;
        burst->end = 0;
        effect_zoom_blur_start(burst, 0x32);
    }

    Sg_SetFocus(0, 0);
    Sg_SetFocus(1, 0);
}
