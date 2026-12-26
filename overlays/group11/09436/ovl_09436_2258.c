/* Effect 09436 (Energy Rain): the task that throws the targets into the air. A target that jumps goes up and falls
 * back to the ground; if it is small enough it turns over once on the way. When its frames are over, it is given back
 * to the battle and gets its damage. */
#include "common.h"
#include "p8_math.h"

#include "ovl_resident.h"
#include "scene.h"


void energy_rain_targets_throw_up_task(P8Task *task) {
    float rotation[16];
    EnergyRainTarget *target = g_scene_work->targets;
    s32 i;

    for (i = 0; i < g_targets.count; i++, target++) {
        if (target->frames > 0) {
            target->frames--;
            if (target->jumps == 1) {
                float left;

                target->velocity.f[1] += target->acceleration.f[1];
                target->start.r[3].f[1] += target->velocity.f[1];
                if (target->start.r[3].f[1] > target->ground.f[1]) {
                    target->start.r[3].f[1] = target->ground.f[1];
                }

                left = (float)target->frames / (float)target->duration;
                target->angle.f[0] = lerp_ang(target->spin.f[0], 0.0f, left);
                target->angle.f[1] = lerp_ang(target->spin.f[1], 0.0f, left);
                target->angle.f[2] = lerp_ang(target->spin.f[2], 0.0f, left);

                if (target->turns == 1) {
                    sceVu0UnitMatrix(rotation);
                    sceVu0RotMatrixZ(rotation, rotation, target->angle.f[2]);
                    sceVu0RotMatrixX(rotation, rotation, target->angle.f[0]);
                    sceVu0RotMatrixY(rotation, rotation, target->angle.f[1]);
                    sceVu0MulMatrix(&target->matrix, &target->start, rotation);
                }
                copy_vec(target->matrix.r[3].f, target->start.r[3].f);
            }
            if (target->frames == 0) {
                effect_target_set_org_mtx(i, 0);
                effect_apply_damage(effect_target_get_chr_id(i), 0);
            }
        }
    }
}
