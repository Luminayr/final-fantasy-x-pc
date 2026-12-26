/* Overlay 09432: event scene of one actor, the sparks round its bone 0x70: four at once, then two more, each time
 * with a flash of the screen, then one every 1 to 8 frames in a ring of twelve until the scene sets state 10000. */
#include "ego_spark.h"
#include "ovl_resident.h"

extern struct Oef2Hdr *g_effect_oef2;

void ego_spark_shower_task(EgoTaskCall *call)
{
    EgoFloat4 center;
    EgoFloat4 position;
    EgoSparkShower *shower = call->context;

    switch (shower->state) {
    case EGO_SPARK_SHOWER_FIRST:
        ego_chr_get_bone_pos(shower->chr, EGO_SPARK_BONE, &center);
        position.w = 1.0f;

        /* one in each quarter round the bone (x, y); frnd() is 1 to 2 */
        position.x = center.x + (frnd() - 0.99f) * 50.0f;
        position.y = center.y + (frnd() - 0.99f) * 50.0f;
        position.z = center.z + (-60.0f) + frnd() * 40.0f;
        ego_spark_spawn(&shower->sparks[0], &position, frnd());

        position.x = center.x + (frnd() - 0.99f) * 50.0f;
        position.y = center.y - (frnd() - 0.99f) * 50.0f;
        position.z = center.z + (-60.0f) + frnd() * 40.0f;
        ego_spark_spawn(&shower->sparks[1], &position, frnd());

        position.x = center.x - (frnd() - 0.99f) * 50.0f;
        position.y = center.y - (frnd() - 0.99f) * 50.0f;
        position.z = center.z + (-60.0f) + frnd() * 40.0f;
        ego_spark_spawn(&shower->sparks[2], &position, frnd());

        position.x = center.x - (frnd() - 0.99f) * 50.0f;
        position.y = center.y + (frnd() - 0.99f) * 50.0f;
        position.z = center.z + (-60.0f) + frnd() * 40.0f;
        ego_spark_spawn(&shower->sparks[3], &position, frnd());

        ego_flash_init(&shower->flash, &g_effect_root);
        shower->flash.current.r = shower->flash.current.g = shower->flash.current.b = 128.0f;
        shower->flash.current.a = 128.0f;
        shower->flash.target.r = shower->flash.target.g = shower->flash.target.b = 0.0f;
        shower->flash.target.a = 128.0f;
        ego_flash_start_fade(&shower->flash, 0.1f, 1);

        ego_se_init(&shower->se, &g_scene_root, &g_root_mat, &g_root_pos, g_effect_oef2, SPARK_DEATH_SE_SPARKS);
        shower->se.flags |= 6;
        ego_se_start(&shower->se, 0);

        shower->count = 4;
        shower->timer = 60;
        shower->state++;
        break;

    case EGO_SPARK_SHOWER_SECOND:
        if (shower->timer <= 0) {
            ego_chr_get_bone_pos(shower->chr, EGO_SPARK_BONE, &center);
            center.x += frnd() * 50.0f + (-75.0f);
            center.y += frnd() * 50.0f + (-75.0f);
            center.z += frnd() * 50.0f + (-75.0f);
            position.x = 1.0f; /* sic: `center` is used from here on */
            ego_spark_spawn(&shower->sparks[shower->count], &center, frnd() + 0.3f);

            shower->flash.current.r = shower->flash.current.g = shower->flash.current.b = 96.0f;
            shower->flash.current.a = 128.0f;
            shower->flash.target.r = shower->flash.target.g = shower->flash.target.b = 0.0f;
            shower->flash.target.a = 128.0f;
            ego_flash_start_fade(&shower->flash, 0.1f, 1);

            shower->count++;
            shower->timer = 15;
            shower->state++;
        }
        break;

    case EGO_SPARK_SHOWER_THIRD:
        if (shower->timer <= 0) {
            ego_chr_get_bone_pos(shower->chr, EGO_SPARK_BONE, &center);
            center.x += frnd() * 50.0f + (-75.0f);
            center.y += frnd() * 50.0f + (-75.0f);
            center.z += frnd() * 50.0f + (-75.0f);
            position.x = 1.0f;
            ego_spark_spawn(&shower->sparks[shower->count], &center, frnd() + 0.3f);

            shower->flash.current.r = shower->flash.current.g = shower->flash.current.b = 96.0f;
            shower->flash.current.a = 128.0f;
            shower->flash.target.r = shower->flash.target.g = shower->flash.target.b = 0.0f;
            shower->flash.target.a = 128.0f;
            ego_flash_start_fade_and_detach(&shower->flash, 0.1f, 1);

            shower->state = EGO_SPARK_SHOWER_RUNS;
            shower->timer = MsRnd() % 8 + 8;
        }
        break;

    case EGO_SPARK_SHOWER_RUNS:
        if (shower->timer <= 0) {
            int slot = shower->count % 12;

            if (shower->sparks[slot].state == EGO_SPARK_FINISHED) {
                ego_chr_get_bone_pos(shower->chr, EGO_SPARK_BONE, &center);
                center.x += frnd() * 50.0f + (-75.0f);
                center.y += frnd() * 50.0f + (-75.0f);
                center.z += frnd() * 50.0f + (-75.0f);
                ego_spark_spawn(&shower->sparks[slot], &center, frnd() - 0.99f);

                shower->count++;
                shower->timer = MsRnd() % 8 + 1;
            }
        }
        break;

    case EGO_SPARK_SHOWER_END:
        ego_task_unlink(call->task);
        ego_task_free(call->task);
        shower->state = EGO_SPARK_FINISHED;
        break;
    }

    shower->timer--;
}
