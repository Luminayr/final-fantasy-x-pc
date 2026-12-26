#include "wakizashi.h"
#include "ovl_resident.h"
#include "externs.h"
#include "vector_ops.h"
#include "p8_math.h"
#include "p8_api.h"

extern P8SeqCmd g_hit_sound_cmds[];
extern P8Targets g_targets;

extern void wakizashi_wave_trail_cb(ParticleProjectile *);
extern void wakizashi_hit_vibrate_cb(P8PObj *);

void wakizashi_waves_launch(void)
{
    P8Vec casterPos;
    P8Vec targetPos;
    WakizashiScene *scene = g_scene;
    ParticleProjectile *wave = scene->waves;
    int i;

    effect_target_get_pos(-1, &casterPos, 3);
    for (i = 0; i < g_targets.count; i++, wave++) {
        float minY;
        float distance;
        int mode;
        float scale;
        P8PObj *hit;
        P8SoundSequence *sound;

        effect_target_get_pos(i, &targetPos, 3);
        minY = casterPos.v.y - 1.0f;
        targetPos.v.y = casterPos.v.y;
        copy_vec(&wave->object.trans, &casterPos);
        copy_vec(wave->target, &targetPos);

        wave->onMove = wakizashi_wave_trail_cb;
        wave->onHit = 0;
        wave->delay = 0;
        wave->flags = 2;
        particle_projectile_start(wave, 1, 20.0f);

        wave->target[0] += wave->velocity[0] * 4.0f;
        wave->target[1] += wave->velocity[1] * 4.0f;
        wave->target[2] += wave->velocity[2] * 4.0f;

        hit = &scene->hits[i];
        distance = vec3_distance(&casterPos, &targetPos) + 10.0f;
        if (effect_target_is_flying(i) == 0) {
            mode = WAKIZASHI_PARTICLE_HIT;
            targetPos.v.y -= 1.0f;
        } else {
            effect_target_get_pos(i, &targetPos, 1);
            mode = WAKIZASHI_PARTICLE_HIT_FLYING;
            if (minY < targetPos.v.y) {
                targetPos.v.y = minY;
            }
        }

        scale = (op_random(0.3f) + 1.0f) * 0.036f;
        particle_mgr_start(&g_particle_mgr, hit, mode, scale, (int)(distance / 20.0f), 0, particle_apply_damage);
        hit->on_tick = wakizashi_hit_vibrate_cb;
        hit->param.chr = effect_target_get_chr_id(i);
        copy_vec(&hit->trans, &targetPos);

        hit->rot.v.y = wrapped_angle(wave->object.rot.v.y + PI);

        sound = &scene->hitSounds[i].sound;
        effect_sound_seq_init(sound, &g_effect_oef2_data, g_hit_sound_cmds);
        hit->attachment = sound;
    }
}
