/* 09642, a short version of Shiva's summoning that no command uses: the start values. Yuna and Shiva both stand at
 * the place of Yuna with matrices of their own; Shiva is still hidden. Two points 15 and 24 units behind them are
 * kept. */
#include "scene.h"
#include "externs.h"
#include "vu0.h"
#include "p8_api.h"

static __inline__ void copy_vec4_a3(void *dst, void *src)
{
    MMI_COPY_VEC_A3(dst, src);
}

extern int g_yuna_motion_seq_done;
extern int g_caster_motion_seq_done;
extern int g_cloak_motion_seq_done;
extern Scene9642 *g_scene_work;

void shiva_summon_short_init_state(void)
{
    P8Vec pos;
    P8Vec rot;
    P8Vec offset;
    Scene9642 *work = g_scene_work;

    effect_target_get_pos(0, &pos, 0);
    copy_vec4_a3(&work->origin.v, &pos);
    rot.v.x = 0.0f;
    rot.v.y = effect_target_get_yaw(0);
    rot.v.z = 0.0f;
    rot.v.w = 0.0f;
    copy_vec4_a3(&work->poses[0].rotation.v, &rot);
    copy_vec4_a3(&work->poses[0].position.v, &pos);
    effect_target_set_org_mtx(0, work->transforms[0].r);
    effect_target_make_scale_rot_mtx(0, work->transforms[0].r, &rot);
    copy_vec4_a3(&work->transforms[0].r[3].f, &work->poses[0].position.v);
    copy_vec4_a3(&work->poses[1].rotation.v, &rot);
    copy_vec4_a3(&work->poses[1].position.v, &pos);
    effect_target_set_org_mtx(-1, work->transforms[1].r);
    effect_target_make_scale_rot_mtx(-1, work->transforms[1].r, &rot);
    copy_vec4_a3(&work->transforms[1].r[3].f, &work->poses[1].position.v);
    effect_target_set_visible_appear(-1, 1);
    effect_target_set_visible(-1, 0);
    effect_target_set_effect_level(-1, 0);
    work->heading = rot.v.y;
    copy_vec4_a3(&work->emissionPosition.v, &work->poses[0].position.v);
    offset.v.x = 0.0f;
    offset.v.y = 0.0f;
    offset.v.z = 15.0f;
    vec3_add_rotated_offset(&rot, &work->emissionPosition.v, &offset);
    copy_vec4_a3(&work->standPosition.v, &work->poses[0].position.v);
    offset.v.x = 0.0f;
    offset.v.y = 0.0f;
    offset.v.z = 24.0f;
    vec3_add_rotated_offset(&rot, &work->standPosition.v, &offset);
    work->finished = 0;
    g_yuna_motion_seq_done = 1;
    g_caster_motion_seq_done = 1;
    g_cloak_motion_seq_done = 1;
}
