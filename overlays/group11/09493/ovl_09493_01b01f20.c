/* Overlay 09493: Energy Rain under water, the explosion at the end: flash, shake, and the targets that are pushed away. */
#include "common.h"
#include "vector_ops.h"

#include "ovl_resident.h"
#include "externs.h"
#include "scene.h"
#include "vu0_overlay.h"
#include "color_flash.h"
extern u8 g_explosion_success_sound_cmds[];
extern u8 g_explosion_miss_sound_cmds[];
extern P8Targets g_targets;
extern void energy_rain_targets_knockback_task(P8Task *);

extern float effect_target_get_height(s32);
extern s32 effect_target_can_move(s32);

void energy_rain_explosion_start(void) {
    float identity[16];
    float rotation[16];
    float direction[4];
    float angles[4];
    EnergyRainWork *work = g_scene_work;
    u8 *soundCmds;
    s32 part;
    P8PObj *obj;
    ColorTrack *flash;
    ParticleShake *shake;
    EnergyRainTarget *target;
    s32 i;
    P8Task *task;

    if (work->success != 0) {
        part = ENERGY_RAIN_PARTICLE_EXPLOSION;
        soundCmds = g_explosion_success_sound_cmds;
    } else {
        part = ENERGY_RAIN_PARTICLE_EXPLOSION_MISS;
        soundCmds = g_explosion_miss_sound_cmds;
    }

    obj = &work->particles[part];
    particle_mgr_start(&g_particle_mgr, obj, part, 0.3f, 0, 0, 0);
    obj->rot.f[1] = work->returnRotation.f[1];
    copy_vec(&obj->trans, &work->targetCenter);
    obj->trans.f[1] -= 0.5f;

    effect_sound_seq_init(&work->sounds[2], &g_effect_oef2_data, soundCmds);
    obj->attachment = &work->sounds[2];

    /* a white flash of 20 frames and a shake of 50 */
    flash = &work->flashes[1];
    set_flash(flash, 0x80, 0x80, 0, 0);
    effect_color_flash_start(flash, 20);

    shake = &work->shake;
    effect_screen_shake_start(shake, 50);
    shake->curve[0][1] = 0.2f;
    shake->curve[1][0] = 3.0f;
    shake->curve[1][1] = 1.5f;
    shake->curve[0][0] = 0.0f;
    shake->curve[0][2] = 0.0f;
    shake->curve[1][2] = 0.0f;
    shake->flags |= 3;

    direction[3] = 1.0f;
    direction[0] = 0.0f;
    direction[1] = 0.0f;
    sceVu0UnitMatrix(identity);

    target = work->targets;
    for (i = 0; i < g_targets.count; i++, target++) {
        /* the throw takes 45 to 50 frames; at its end the target gets the damage */
        effect_target_get_root_mtx(i, &target->matrix);
        copy_vec(&target->ground, &target->matrix.r[3]);
        effect_target_set_org_mtx(i, &target->matrix);
        target->frames = target->duration = rand() % 6 + 45;
        target->jumps = effect_target_can_move(i);
        if (target->jumps == 1) {
            float width, height;
            /* Away from the explosion with 1.2 units a frame and slowed down so that it stands still at the end. One
             * turn forwards or backwards on the way, but only small targets really turn. */
            vec3_dir_to_pitch_yaw(angles, &target->ground, &work->targetCenter);
            direction[2] = 1.2f;
            sceVu0RotMatrixX(rotation, identity, angles[0]);
            sceVu0RotMatrixY(rotation, rotation, angles[1]);
            sceVu0ApplyMatrix(target->velocity.f, rotation, direction);
            OVL_DIV_XYZ(target->acceleration.f, target->velocity.f, -(float)target->frames);
            sceVu0CopyMatrix(&target->start, &target->matrix);
            target->angle.f[0] = 0.0f;
            target->angle.f[1] = 0.0f;
            target->angle.f[2] = 0.0f;
            if ((rand() & 1) == 0) {
                target->spin.f[0] = 6.2831855f;
            } else {
                target->spin.f[0] = -6.2831855f;
            }
            target->spin.f[1] = op_random(0.31415927f);
            target->spin.f[2] = op_random(1.5707964f);
            width = effect_target_get_width(i);
            height = effect_target_get_height(i);
            if (width <= 13.0f && height <= 26.0f) {
                target->turns = 1;
            } else {
                target->turns = 0;
            }
        } else {
            /* a target that cannot be thrown away gets the damage after 4 frames */
            target->frames = 4;
        }
    }

    task = effect_task_alloc(energy_rain_targets_knockback_task);
    task->group = 1;
    effect_task_enqueue(task);
    /* after 50 frames the picture gets its light back; the picture that follows the sword goes away */
    effect_screen_fade_gray_start(&work->fades[2], 0.5f, 1.0f, 30, 50);
    work->fades[2].start[0] = 0.6f;
    op_et_weapon_afterimage_fade(work->afterimage);
    work->afterimage = -1;
}
