/* Effect 09441 (Tornado): the whirlwind is put 130 units in front of the center, on the side of the caster, and has
 * 120 frames to move into the center. The caster is put 105 units in front of it. */
#include "scene.h"
#include "vu0.h"
#include "p8_api.h"

void tornado_reposition_start(void) {
    float position[4];
    float rotation[4];
    float offset[4];
    SceneWork_09441 *work = g_scene;

    MMI_COPY_VEC_A3(work->objects[0].trans.f, work->center);
    rotation[0] = 0.0f;
    rotation[1] = work->targetYaw;
    rotation[2] = 0.0f;
    rotation[3] = 0.0f;
    offset[0] = 0.0f;
    offset[1] = 0.0f;
    offset[2] = 130.0f;
    offset[3] = 1.0f;
    vec3_add_rotated_offset(rotation, work->objects[0].trans.f, offset);

    work->objects[0].on_tick = 0;
    MMI_COPY_VEC_A3(work->moveStart, work->objects[0].trans.f);
    work->moveFrames = 120;
    MMI_COPY_VEC_A3(position, work->center);
    offset[0] = 0.0f;
    offset[1] = 0.0f;
    offset[2] = 105.0f;
    offset[3] = 1.0f;
    vec3_add_rotated_offset(rotation, position, offset);
    effect_target_set_pos(-1, position);
}
