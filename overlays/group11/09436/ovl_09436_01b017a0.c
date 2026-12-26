#include "p8_motion.h"
#include "effect_script.h"
#include "vu0.h"
#include "scene.h"

extern P8Motion g_caster_motion_seq;
extern const P8MotCmd g_leap_off_motion_cmds[];

void energy_rain_vault_step(EffectScript *script)
{
    EnergyRainWork *work = g_scene_work;
    float *position;

    if (work->vaultFrames > 0) {
        work->vaultFrames--;
    }
    position = work->casterPosition.f;
    VU0_ADD_XYZ_INPLACE(position, work->vaultStep.f);

    if (work->vaultFrames == 8) {
        effect_motion_seq_init(-1, &g_caster_motion_seq, g_leap_off_motion_cmds);
    }
    if (work->vaultFrames == 1) {
        ParticlePoseView *hit = (ParticlePoseView *)&work->particles[6];
        particle_mgr_start(&g_particle_mgr, (P8PObj *)hit, ENERGY_RAIN_PARTICLE_VAULT_HIT, 0.25f, 0, 0, 0);
        MMI_COPY_VEC_A3(hit->translation, work->vaultEnd.f);
        hit->rotation[1] = work->yaw;
        hit->offset[1] = -4.0f;
        hit->offset[2] = -6.0f;
        effect_target_set_damage_motion(work->target, 13);
    }
    if (work->vaultFrames <= 0) {
        MMI_COPY_VEC_A3(position, work->vaultEnd.f);
        script->state = EFFECT_SCRIPT_RUNNING;
    }
}
