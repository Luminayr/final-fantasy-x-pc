/* Effect 09436 (Energy Rain): plans the backflip away from the target. It ends in front of the target, 50 units and
 * its width away and 80 above the ground of the caster, only 30 in the scenes that are listed for it, and takes at
 * least 35 frames. At its end the caster looks at the center of all targets. */
#include "common.h"
#include "vector_ops.h"
#include "ovl_resident.h"
#include "scene.h"

void energy_rain_plan_backflip(void) {
    float dest_pos[4];
    float offset[4];
    float rot[4];
    EnergyRainWork *work = g_scene_work;
    s32 frames;

    if (work->lowBackflipScene == -1) {
        offset[1] = -80.0f;
    } else {
        offset[1] = -30.0f;
    }

    effect_target_get_pos(work->target, dest_pos, 0);
    rot[0] = 0.0f;
    rot[1] = work->yaw;
    rot[2] = 0.0f;
    rot[3] = 0.0f;
    offset[0] = 0.0f;
    offset[2] = effect_target_get_width(work->target) + 50.0f;
    offset[3] = 1.0f;
    dest_pos[1] = work->origin.f[1];
    vec3_add_rotated_offset(rot, dest_pos, offset);

    copy_vec(&work->backflipEnd, dest_pos);
    work->returnRotation.f[1] = work->yaw;
    frames = (s32)(vec3_distance(&work->vaultEnd, dest_pos) * 0.5f);
    if (frames < 35) {
        frames = 35;
    }
    work->backflipFrames = frames;
    work->backflipDuration = frames;
    effect_targets_get_center_pos(&work->targetCenter);
    if (MsGetBattleScene() == 0x018B0046) {
        work->targetCenter.f[1] = work->origin.f[1];
    } else {
        work->targetCenter.f[1] = effect_target_get_ground_y(0);
    }
    vec3_dir_to_pitch_yaw(&work->returnRotation, dest_pos, &work->targetCenter);
}
