/* Overlay 09492: Slice & Dice under water, the parts of a dash: start of the attack, the swim to the waypoint, the
 * glide past the target with its bubbles, and the tests that end them. */
#include "scene.h"
#include "animated_particle_slot.h"
#include "ovl_resident.h"
#include "p8_api.h"

extern void MsSetAllBodyHit(int);
extern void MsSetChrMoveFlagAll(int);

extern void effect_target_set_move_flag(int, int);

int slice_dice_near_waypoint_3d(TargetMotion_09492 *motion)
{
    float pos[4];

    effect_target_get_pos(-1, pos, 0);
    return vec3_distance(pos, motion->waypoint) < 30.0f;
}

int slice_dice_near_dest_3d(TargetMotion_09492 *motion)
{
    float pos[4];

    effect_target_get_pos(-1, pos, 0);
    return vec3_distance(pos, motion->destination) < 30.0f;
}

void slice_dice_combo_init(void)
{
    TargetScene *scene = g_scene;
    TargetMotion_09492 *motion = &scene->motion;

    motion->count = effect_targets_pick_weighted_hits(motion->targets);
    motion->next = 0;
    motion->phase = SLICE_DICE_START_DASH;
    motion->unk97C = 0;
    if (motion->preset != -1) {
        motion->phase = SLICE_DICE_START_PRESET_DASH;
    } else {
        MsSetAllBodyHit(1);
    }
    MsSetChrMoveFlagAll(0);
    effect_target_set_move_flag(-1, 1);
}

void slice_dice_set_pos_clamped(float *pos)
{
    TargetScene *scene = g_scene;

    if (scene->motion.limitRadius == 1) {
        float center[4];
        effect_get_map_center(center);
        if (vec3_distance_xz(center, pos) >= 98.0f) {
            return;
        }
    }
    effect_target_set_pos(-1, pos);
}

int slice_dice_uw_dash_step_3d(TargetMotion_09492 *motion)
{
    float pos[4];
    float rotation[4];
    float offset[4];

    if (motion->duration == 0 || motion->remaining <= 0) {
        return 1;
    }
    effect_target_get_pos(-1, pos, 0);
    vec3_dir_to_pitch_yaw(rotation, pos, motion->pivot);
    rotation[2] = 0.0f;
    offset[0] = 0.0f;
    offset[1] = 0.0f;
    offset[2] = -3.5f;
    offset[3] = 1.0f;
    vec3_add_rotated_offset(rotation, pos, offset);
    slice_dice_set_pos_clamped(pos);
    motion->remaining--;
    return motion->remaining <= 0;
}

void slice_dice_uw_emit_bubbles(void)
{
    float pos[4];
    ShapeAnimation *shape;
    int i;

    shape = *particle_mgr_get_shape_anim(&g_particle_mgr, 3);
    effect_target_get_pos(-1, pos, 0);
    for (i = 0; i < 1; i++) {
        AnimatedParticleSlot *bubble = animated_particle_pool_alloc();
        if (bubble == 0) {
            break;
        }
        shape_player_init(&bubble->animation, shape);
        bubble->pos[0] = pos[0] + op_random(5.0f);
        bubble->pos[1] = pos[1];
        bubble->pos[2] = pos[2] + op_random(5.0f);
        bubble->pos[3] = 1.0f;
        bubble->velocity[0] = op_random(0.25f);
        bubble->velocity[1] = -(op_random(0.5f) + 0.2f);
        bubble->velocity[2] = op_random(0.25f);
        bubble->angle = op_random(3.1415927f);
        bubble->acceleration[0] = 0.0f;
        bubble->acceleration[1] = -0.02f;
        bubble->acceleration[2] = 0.0f;
        bubble->accelerationScale = 1.0f;
        bubble->baseScale = (op_random(0.2f) + 1.0f) * 0.02f;
        bubble->life = 0x18;
        bubble->colorDuration = 0x18;
        bubble->endColor.rgba[3] = 0;
    }
}

int slice_dice_decel_step(TargetMotion_09492 *motion)
{
    float pos[4];
    float t;
    int i;

    if (motion->remaining > 0) {
        motion->remaining--;
    }
    t = (float)motion->remaining / (float)motion->duration;
    for (i = 0; i < 3; i++) {
        float distance = motion->end[i] - motion->start[i];
        pos[i] = motion->start[i] + curve_blend_5pt(distance, distance * 1.1f, distance * 0.8f, distance * 0.4f, 0.0f, t);
    }
    slice_dice_set_pos_clamped(pos);
    if (motion->remaining < 20) {
        slice_dice_uw_emit_bubbles();
    }
    return motion->remaining <= 0;
}
