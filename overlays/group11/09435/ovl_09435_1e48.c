/* Overlay 09435: Slice & Dice, the parts of a dash: start of the attack, the run to the way point, the slide past the
 * target with its dust, and the tests that end them. The caster stays inside a circle round the center of the map if
 * limitRadius is set. */
#include "ffx/oef2.h"
#include "motion.h"
#include "animated_particle_slot.h"
#include "ovl_resident.h"
#include "p8_api.h"

extern void MsSetAllBodyHit(int);
extern void MsSetChrMoveFlagAll(int);

extern void effect_target_set_move_flag(int, int);

int slice_dice_near_waypoint_xz(TargetMotion_09435 *motion)
{
    float pos[4];

    effect_target_get_pos(-1, pos, 0);
    return vec3_distance_xz(pos, motion->waypoint) < 30.0f;
}

int slice_dice_near_dest_xz(TargetMotion_09435 *motion)
{
    float pos[4];

    effect_target_get_pos(-1, pos, 0);
    return vec3_distance_xz(pos, motion->destination) < 30.0f;
}

void slice_dice_combo_init(void)
{
    TargetScene *scene = g_scene_work;
    TargetMotion_09435 *motion = &scene->motion;

    motion->count = effect_targets_pick_weighted_hits(motion->targets);
    motion->next = 0;
    motion->phase = SLICE_DICE_START_DASH;
    motion->unk980 = 0;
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
    TargetMotion_09435 *motion = &g_scene_work->motion;

    if (motion->limitRadius == 1) {
        float center[4];
        effect_get_map_center(center);
        if (vec3_distance_xz(center, pos) >= motion->radius - 2.0f) {
            return;
        }
    }
    effect_target_set_pos(-1, pos);
}

int slice_dice_dash_step_xz(TargetMotion_09435 *motion)
{
    float pos[4];

    if (motion->duration == 0 || motion->remaining <= 0) {
        return 1;
    }
    effect_target_get_pos(-1, pos, 0);
    pos[0] += motion->velocity[0];
    pos[2] += motion->velocity[2];
    slice_dice_set_pos_clamped(pos);
    motion->remaining--;
    return motion->remaining <= 0;
}

void slice_dice_emit_skid_dust(void)
{
    float pos[4];
    ShapeAnimation *shape;
    int i;

    shape = op_oef2_a_get(&g_effect_oef2_data, OEF2_TABLE_DATA, 0);
    effect_target_get_pos(-1, pos, 3);
    pos[1] -= 2.0f;
    for (i = 0; i < 1; i++) {
        AnimatedParticleSlot *dust = animated_particle_pool_alloc();
        if (dust == 0) {
            break;
        }
        shape_player_init(&dust->animation, shape);
        dust->pos[0] = pos[0] + op_random(5.0f);
        dust->pos[1] = pos[1];
        dust->pos[2] = pos[2] + op_random(5.0f);
        dust->pos[3] = 1.0f;
        dust->velocity[0] = op_random(0.25f);
        dust->velocity[1] = -op_random_p(0.25f);
        dust->velocity[2] = op_random(0.25f);
        dust->angle = op_random(3.1415927f);
        dust->acceleration[0] = 0.0f;
        dust->acceleration[1] = 0.01f;
        dust->acceleration[2] = 0.0f;
        dust->accelerationScale = 1.0f;
        dust->baseScale = (op_random(0.2f) + 1.0f) * 0.4f;
        dust->life = 0x20;
        dust->colorDuration = 0;
    }
}

int slice_dice_decel_step(TargetMotion_09435 *motion)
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
        slice_dice_emit_skid_dust();
    }
    return motion->remaining <= 0;
}
