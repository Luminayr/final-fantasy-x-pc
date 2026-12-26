#include "common.h"
#include "p8_math.h"
#include "ovl_resident.h"
#include "scene.h"

extern P8Targets g_targets;

/* Integrate acceleration into the velocity vector. */
#define ADD_VELOCITY(velocity, acceleration)                                                       \
    VU0_ADD_XYZ_INPLACE(velocity, acceleration)

void energy_rain_targets_knockback_task(P8Task *task)
{
    float mat[16];
    EnergyRainWork *work = g_scene_work;
    EnergyRainTarget *target = work->targets;
    int i;

    for (i = 0; i < g_targets.count; i++, target++) {
        float *velocity = target->velocity.f;
        if (target->frames > 0) {
            target->frames--;
            if (target->jumps == 1) {
                float t;

                ADD_VELOCITY(velocity, target->acceleration.f);
                VU0_ADD_XYZ(target->start.r[3].f, target->start.r[3].f, velocity);

                t = (float)target->frames / (float)target->duration;
                target->angle.f[0] = lerp_ang(target->spin.f[0], 0.0f, t);
                target->angle.f[1] = lerp_ang(target->spin.f[1], 0.0f, t);
                target->angle.f[2] = lerp_ang(target->spin.f[2], 0.0f, t);

                if (target->turns == 1) {
                    sceVu0UnitMatrix(mat);
                    sceVu0RotMatrixZ(mat, mat, target->angle.f[2]);
                    sceVu0RotMatrixX(mat, mat, target->angle.f[0]);
                    sceVu0RotMatrixY(mat, mat, target->angle.f[1]);
                    sceVu0MulMatrix(&target->matrix, &target->start, mat);
                }
                copy_vec(&target->matrix.r[3], target->start.r[3].f);
            }
            if (target->frames == 0) {
                effect_target_set_org_mtx(i, 0);
                effect_target_set_pos(i, target->matrix.r[3].f);
                effect_apply_damage(effect_target_get_chr_id(i), 0);
            }
        }
    }
}
