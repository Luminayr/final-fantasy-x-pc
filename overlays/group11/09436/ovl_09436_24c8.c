/* Overlay 09436: Energy Rain, the explosion at the end: flash, shake, and the targets that are thrown up. */
#include "particle_shake.h"
#include "p8_types.h"
#include "common.h"
#include "vector_ops.h"

#include "ovl_resident.h"
#include "scene.h"
extern P8SeqCmd g_explosion_success_sound_cmds[];
extern P8SeqCmd g_explosion_miss_sound_cmds[];

extern s32 effect_target_can_jump(s32);
extern float effect_target_get_height(s32);
extern void energy_rain_targets_throw_up_task(P8Task *);
struct Chr;

void energy_rain_explosion_start(void) {
    EnergyRainWork *work = g_scene_work;
    s32 part;
    void *soundCmds;
    P8PObj *obj;
    ColorTrack *flash;
    ParticleShake *shake;
    EnergyRainTarget *target;
    s32 i;
    P8Task *task;

    if (work->damageLimit != 0) {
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
    effect_sound_seq_init(&work->explosionSound, &g_effect_oef2_data, soundCmds);
    obj->attachment = &work->explosionSound;

    /* a white flash of 20 frames and a shake of 50 */
    flash = &work->explosionFlash;
    flash->start[3] = 0x80;
    flash->start[2] = 0x80;
    flash->start[1] = 0x80;
    flash->start[0] = 0x80;
    flash->end[0] = 0x80;
    flash->end[1] = 0x80;
    flash->end[2] = 0x80;
    flash->end[3] = 0;
    flash->delay = 0;
    flash->blend = 0x48;
    flash->fix = 0;
    effect_color_flash_start(flash, 0x14);

    shake = &work->shake;
    effect_screen_shake_start(shake, 50);
    shake->flags |= 3;
    shake->curve[0][1] = 0.2f;
    shake->curve[1][0] = 3.0f;
    shake->curve[1][1] = 1.5f;
    shake->curve[0][2] = 0.0f;
    shake->curve[1][2] = 0.0f;
    shake->curve[0][0] = 0.0f;

    target = work->targets;
    for (i = 0; i < g_targets.count; i++, target++) {
        s32 duration;
        float minusHalfTime;
        s32 canJump;

        /* the throw takes 45 to 50 frames; at its end the target gets the damage */
        effect_target_get_root_mtx(i, &target->matrix);
        copy_vec(&target->ground, &target->matrix.r[3]);
        effect_target_set_org_mtx(i, &target->matrix);

        duration = rand() % 6 + 45;
        target->duration = duration;
        target->frames = duration;
        minusHalfTime = (float)duration * -0.5f;
        canJump = effect_target_can_jump(i);
        target->jumps = canJump;
        if (canJump == 1) {
            float width;
            float height;

            /* Up with 4 units a frame and slowed down so that it is back on the ground at the end. One turn forwards
             * or backwards on the way, but only small targets really turn. */
            target->velocity.f[1] = -4.0f;
            target->acceleration.f[1] = -4.0f / minusHalfTime;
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
            /* a target that cannot be thrown up gets the damage after 4 frames */
            target->frames = 4;
        }
    }

    task = effect_task_alloc(energy_rain_targets_throw_up_task);
    task->group = 1;
    effect_task_enqueue(task);
    /* after 50 frames the picture gets its light back; the picture that follows the sword goes away */
    effect_screen_fade_gray_start(&work->fades[2], 0.5f, 1.0f, 30, 50);
    work->fades[2].start[0] = 0.6f;
    op_et_weapon_afterimage_fade(work->afterimage);
    work->afterimage = -1;
}
