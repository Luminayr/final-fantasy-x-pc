/* Effect 09689 (Death): the scene task of a monster's death, run every tick by the Ego task queue. The monster is
 * five characters: the first plays its last motions while particle bursts go off at it; the other four shake, throw
 * out sprites, sink together and fade away. The scene opens with a white flash and a sound, and ends with a blast
 * particle and a fade-out of the screen. */
#include "death_scene.h"
#include "ego_objects.h"

#include "ovl_resident.h"
#include "externs.h"

extern s32 Ch_EffectGetEffectLevel(void *);
extern void Ch_EffectSetEffectLevel(void *, s32);
extern void ego_death_boss_motion_start(DeathMotion *, EgoChr *);
extern void ego_death_burst_spawner_start(DeathBurstSpawner *, EgoChr *);
extern void ego_death_cluster_start(DeathCluster *, EgoChr *);
extern void Sg_FadeOutW(s32);

void ego_death_scene_task(EgoTaskCall *call) {
    DeathScene *scene = call->context;

retry:
    switch (scene->state) {
        case DEATH_SCENE_SETUP: {
            EgoFloat4 matrix[4];
            EgoFloat4 offset;

            ego_chr_init(&scene->characters[0], &g_scene_root, 0x14, 0);
            ego_chr_init(&scene->characters[1], &g_scene_root, 0x15, 0);
            ego_chr_init(&scene->characters[2], &g_scene_root, 0x16, 0);
            ego_chr_init(&scene->characters[3], &g_scene_root, 0x17, 0);
            ego_chr_init(&scene->characters[4], &g_scene_root, 0x18, 0);

            scene->characters[0].i70 = 1;
            Ch_EffectSetEffectLevel((Chr *)scene->characters[0].chr,
                                    Ch_EffectGetEffectLevel((Chr *)scene->characters[0].chr) & ~0x30);
            ego_death_boss_motion_start(&scene->motion, &scene->characters[0]);
            ego_death_burst_spawner_start(&scene->spawner, &scene->characters[0]);
            ego_death_cluster_start(&scene->cluster, &scene->characters[1]);

            ego_flash_init(&scene->flash, &g_effect_root);
            scene->flash.current.r = scene->flash.current.g = scene->flash.current.b = 255.0f;
            scene->flash.current.a = 128.0f;
            scene->flash.target.r = scene->flash.target.g = scene->flash.target.b = 0.0f;
            scene->flash.target.a = 128.0f;
            ego_flash_start_fade_and_detach(&scene->flash, 0.025f, 1);

            ego_vec_init(&scene->blastPosition, &g_scene_root);
            offset.x = 0.0f;
            offset.y = 0.0f;
            offset.z = -1000.0f;
            offset.w = 1.0f;
            ego_chr_get_root_mtx(&scene->characters[0], matrix);
            sceVu0ApplyMatrix(&scene->blastPosition.v, matrix, &offset);

            ego_se_init(&scene->sound, &g_scene_root, &g_root_mat, &scene->blastPosition, g_effect_oef2, 0);
            ego_se_start(&scene->sound, 0);

            scene->timer = 30;
            scene->state = DEATH_SCENE_WAIT;
            goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        case DEATH_SCENE_WAIT:
            if (scene->timer <= 0) {
                scene->timer = 130;
                scene->state = DEATH_SCENE_START_BLAST;
                goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
            }
            break;
        case DEATH_SCENE_START_BLAST:
            if (scene->timer <= 0) {
                ego_vec_init(&scene->blastScale, &g_scene_root);
                scene->blastScale.v.x = 1.0f;
                scene->blastScale.v.y = 1.0f;
                scene->blastScale.v.z = 1.0f;
                scene->blastScale.v.w = 0.3f;
                ego_std_mat_init(&scene->blastTransform, &g_scene_root, &g_root_mat, &scene->blastPosition,
                                 &g_root_rot, &scene->blastScale);
                ego_part_init(&scene->blast, &g_effect_root, &scene->blastTransform, g_particle_cfg,
                              &g_particle_heap_mgr, 0);

                scene->spawner.state = DEATH_SPAWNER_END;
                scene->motion.state = DEATH_MOTION_END;
                scene->timer = 220;
                scene->state++;
            }
            break;
        case DEATH_SCENE_FADE_OUT:
            if (scene->timer == 0) {
                Sg_FadeOutW(90);
                Ch_EffectSetEffectLevel((Chr *)scene->characters[0].chr, 0);
                scene->timer = 60;
                scene->state++;
            }
            break;
        case DEATH_SCENE_STOP_BLAST:
            if (scene->timer == 0) {
                if ((scene->blast.flags & 4) == 0) {
                    ego_part_free(&scene->blast);
                    ego_part_stop(&scene->blast);
                }
                scene->state = DEATH_SCENE_END;
                goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
            }
            break;
        case DEATH_SCENE_END:
            ego_chr_set_transparent(&scene->characters[0], 1.0f, 0);
            ego_chr_detach(&scene->characters[0]);
            ego_chr_restore(&scene->characters[0]);
            ego_task_unlink(call->task);
            break;
    }
    scene->timer--;
}
