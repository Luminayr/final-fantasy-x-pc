/* 09474, Yojimbo is summoned: moves the position of Yuna 50 units forward and 20 to the side, and puts the dog
 * Daigoro there, turned like her. */
#include "common.h"
#include "yojimbo_scene.h"
#include "vector_ops.h"

void yojimbo_summon_daigoro_place(void) {
    float rot[4];
    float offset[4];
    YojimboWork *work = g_scene;

    rot[0] = 0.0f;
    rot[1] = work->yaw;
    rot[2] = 0.0f;
    rot[3] = 0.0f;
    offset[0] = -20.0f;
    offset[1] = 0.0f;
    offset[2] = -50.0f;
    offset[3] = 1.0f;
    vec3_add_rotated_offset(rot, &work->yunaPosition, offset);

    effect_target_set_org_mtx(1, &work->daigoroMatrix);
    copy_vec(&work->daigoroRotation, &work->yunaRotation);
    copy_vec(&work->daigoroPosition, &work->yunaPosition);
    effect_target_make_scale_rot_mtx(1, &work->daigoroMatrix, &work->daigoroRotation);
}
