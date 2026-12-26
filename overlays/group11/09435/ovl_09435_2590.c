/* Overlay 09435: Slice & Dice, the state machine of the dashes. It also turns the caster to the next target, and lets
 * the effect script go on after the last one. */
#include "motion.h"
#include "effect_script.h"
#include "p8_api.h"
#include "p8_math.h"

extern void slice_dice_dash_setup(TargetMotion_09435 *);
extern int slice_dice_near_waypoint_xz(TargetMotion_09435 *);
extern int slice_dice_near_dest_xz(TargetMotion_09435 *);
extern int slice_dice_dash_step_xz(TargetMotion_09435 *);
extern int slice_dice_decel_step(TargetMotion_09435 *);
extern void slice_dice_strike_start(TargetMotion_09435 *);
extern void slice_dice_return_start(TargetMotion_09435 *);

void slice_dice_combo_update(EffectScript *script)
{
    float pos[4];
    TargetMotion_09435 *motion = &g_scene_work->motion;

    switch (motion->phase) {
    case SLICE_DICE_START_DASH:
        slice_dice_dash_setup(motion);
        motion->phase = SLICE_DICE_DASH;
        motion->next++;
        break;
    case SLICE_DICE_DASH:
        {
            int done = slice_dice_dash_step_xz(motion);
            int near = slice_dice_near_waypoint_xz(motion);
            if (near == 1 || done == 1) {
                slice_dice_strike_start(motion);
                motion->phase = SLICE_DICE_GLIDE;
            }
        }
        break;
    case SLICE_DICE_GLIDE:
        {
            int done = slice_dice_decel_step(motion);
            if (done == 1) {
                if (motion->next < motion->count) {
                    motion->phase = SLICE_DICE_START_DASH;
                } else {
                    effect_motion_seq_end(&g_caster_motion_seq, 0);
                    script->state = done; /* 1, EFFECT_SCRIPT_RUNNING */
                }
            } else if (motion->remaining == 0x17) {
                effect_target_get_pos(-1, pos, 0);
                effect_se_3d_play(&g_effect_oef2_data, 0, pos, 0x100);
                copy_vec4_a3(motion->turnRotation, motion->targetRotation);
                motion->turnFrames = 10;
            }
        }
        break;
    case SLICE_DICE_START_PRESET_DASH:
        slice_dice_dash_setup(motion);
        motion->phase = SLICE_DICE_PRESET_DASH;
        break;
    case SLICE_DICE_PRESET_DASH:
        {
            int done = slice_dice_dash_step_xz(motion);
            int near = slice_dice_near_dest_xz(motion);
            if (near == 1 || done == 1) {
                slice_dice_return_start(motion);
                motion->phase = SLICE_DICE_GLIDE;
            }
        }
        break;
    }

    if (motion->turnFrames > 0) {
        float yaw;
        float t;
        motion->turnFrames--;
        yaw = angle_unwrap_signed(motion->initialRotation[1], motion->turnRotation[1]);
        t = (float)motion->turnFrames / 10.0f;
        yaw = wrapped_angle(yaw * (1.0f - t) + motion->initialRotation[1] * t);
        effect_target_set_yaw(-1, yaw);
    }
}
