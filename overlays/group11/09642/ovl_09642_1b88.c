/* 09642, a short version of Shiva's summoning that no command uses: Yuna is moved 25 units to the side and 15 back
 * and turned by 45 degrees, and the cloak with her. After 85 frames the picture goes from half to full brightness in
 * 30. */
#include "scene.h"

#include "vector_ops.h"
#include "externs.h"
#include "p8_api.h"
#include "p8_math.h"

extern Scene9642 *g_scene_work;

void shiva_summon_short_yuna_reposition_fade_out(void)
{
    P8Vec rot;
    P8Vec offset;
    Scene9642 *work = g_scene_work;

    wrap_angle(&work->poses[0].rotation.v.y, 0.7853982f);

    rot.v.x = 0.0f;
    rot.v.y = work->heading;
    rot.v.z = 0.0f;
    rot.v.w = 0.0f;
    offset.v.x = 25.0f;
    offset.v.y = 0.0f;
    offset.v.z = 15.0f;
    offset.v.w = 1.0f;
    vec3_add_rotated_offset(&rot, &work->poses[0].position.v, &offset);
    effect_target_make_scale_rot_mtx(0, work->transforms[0].r, &work->poses[0].rotation.v);
    copy_vec4_a3(&work->poses[2].rotation.v, &work->poses[0].rotation.v);
    copy_vec4_a3(&work->poses[2].position.v, &work->poses[0].position.v);
    effect_target_make_scale_rot_mtx(1, work->transforms[2].r, &work->poses[2].rotation.v);
    effect_screen_fade_gray_start(&work->fades[1], 0.5f, 1.0f, 0x1E, 0x55);
}
