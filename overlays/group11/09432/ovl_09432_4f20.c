/* Effect 09432: event scene of one actor that the event script has placed. The actor plays its motions while it
 * sinks, then rises, drifts away and turns; sparks appear at random places around it, the first ones with screen
 * flashes. Three more particle effects follow, one with another flash, and then the actor fades out in 60 frames.
 * This main task starts the three smaller tasks and ends when they have ended. No command record names this effect. */
#include "ego_spark.h"
#include "ovl_resident.h"

/* Steps of the scene, in the order in which they run. */
enum SparkDeathStep {
    SPARK_DEATH_SETUP = 0,
    SPARK_DEATH_WAIT = 20,
    SPARK_DEATH_START_GLOW = 10,
    SPARK_DEATH_START_BLAST = 11,
    SPARK_DEATH_START_SMOKE = 12,
    SPARK_DEATH_WAIT_FADE = 30,
    SPARK_DEATH_FADE_ACTOR = 31,
    SPARK_DEATH_STOP_TASKS = 32,
    SPARK_DEATH_END = 10000
};

typedef struct SparkDeathScene {
    EgoTask task;
    u32 state;                  /* 0x0018 */
    int timer;                  /* 0x001C */
    EgoSparkShower shower;      /* 0x0020 */
    EgoActorMotion motion;      /* 0x22B0 */
    EgoRiseAndDrift drift;      /* 0x22D4 */
    u8 pad2304[0x0C];
    EgoChr chr;                 /* 0x2310 */
    EgoIVec chrAngle;           /* 0x23B0 */
    EgoVec blastPosition;       /* 0x23E0 */
    EgoVec blastScale;          /* 0x2410 */
    EgoVec chrPosition;         /* 0x2440 */
    EgoVec chrScale;            /* 0x2470 */
    EgoVec smokeScale;          /* 0x24A0 */
    EgoVec glowScale;           /* 0x24D0 */
    EgoStdMat blastTransform;   /* 0x2500 */
    EgoStdMat chrTransform;     /* 0x2650 */
    EgoStdMat smokeTransform;   /* 0x27A0 */
    EgoStdMat glowTransform;    /* 0x28F0 */
    EgoNdPart blast;            /* 0x2A40 */
    EgoNdPart glow;             /* 0x2B40 */
    EgoNdPart smoke;            /* 0x2C40 */
    SceneTranslation center;    /* 0x2D40 */
    ColorTransition flash;      /* 0x2D90 */
} SparkDeathScene;


extern s32 Ch_EffectGetEffectLevel(struct Chr *chr);
extern void Ch_EffectSetEffectLevel(struct Chr *, int);
extern void ego_spark_shower_start(EgoSparkShower *, EgoChr *);
extern void ego_actor_motion_start(EgoActorMotion *, EgoChr *);

void ego_spark_death_scene_task(EgoTaskCall *call)
{
    SparkDeathScene *scene = call->context;

retry:
    switch (scene->state) {
    case SPARK_DEATH_SETUP:
        ego_chr_init(&scene->chr, &g_scene_root, 20, 1);
        scene->chr.i70 = 1;
        ego_vec_init(&scene->chrPosition, &g_scene_root);
        ego_chr_get_pos(&scene->chr, &scene->chrPosition.v);
        scene->chrPosition.v.w = 1.0f;
        ego_ivec_init(&scene->chrAngle, &g_scene_root);
        ego_chr_get_yaw16(&scene->chr, &scene->chrAngle.v);
        ego_vec_init(&scene->chrScale, &g_scene_root);
        ego_chr_get_scale(&scene->chr, &scene->chrScale.v);
        ego_std_mat_init(&scene->chrTransform, &g_scene_root, &g_root_mat, &scene->chrPosition, &scene->chrAngle,
                         &scene->chrScale);

        ego_rt_pos2_init(&scene->center, &g_scene_root, &scene->chrTransform);
        scene->center.translation[0] = 2000.0f;
        scene->center.translation[1] = 10000.0f;
        scene->center.translation[2] = 15000.0f;
        ego_chr_set_org_mtx(&scene->chr, &scene->chrTransform);
        Ch_EffectSetEffectLevel((Chr *)scene->chr.chr, Ch_EffectGetEffectLevel((Chr *)scene->chr.chr) & ~0x10);

        ego_actor_motion_start(&scene->motion, &scene->chr);
        ego_spark_shower_start(&scene->shower, &scene->chr);
        ego_rise_and_drift_start(&scene->drift, &scene->chrTransform);

        scene->state = SPARK_DEATH_WAIT;
        scene->timer = 30;
        goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */

    case SPARK_DEATH_WAIT:
        if (scene->timer <= 0) {
            scene->timer = 135;
            scene->state = SPARK_DEATH_START_GLOW;
            goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;

    case SPARK_DEATH_START_GLOW:
        if (scene->timer <= 0) {
            ego_vec_init(&scene->glowScale, &g_scene_root);
            scene->glowScale.v.z = scene->glowScale.v.y = scene->glowScale.v.x = 1.0f;
            scene->glowScale.v.w = 2.0f;
            ego_std_mat_init(&scene->glowTransform, &g_scene_root, &g_root_mat, &scene->center.node, &g_root_rot,
                             &scene->glowScale);
            ego_part_init(&scene->glow, &g_effect_root, &scene->glowTransform, g_particle_cfg, &g_particle_heap_mgr,
                          SPARK_DEATH_PARTICLE_GLOW);

            scene->timer = 65;
            scene->state++;
        }
        break;

    case SPARK_DEATH_START_BLAST:
        if (scene->timer == 0) {
            ego_vec_init(&scene->blastPosition, &g_scene_root);
            sceVu0CopyVector(&scene->blastPosition.v, &scene->center.node.v);
            ego_vec_init(&scene->blastScale, &g_scene_root);
            scene->blastScale.v.z = scene->blastScale.v.y = scene->blastScale.v.x = 1.0f;
            scene->blastScale.v.w = 0.48999998f;
            ego_std_mat_init(&scene->blastTransform, &g_scene_root, &g_root_mat, &scene->blastPosition, &g_root_rot,
                             &scene->blastScale);
            ego_part_init(&scene->blast, &g_effect_root, &scene->blastTransform, g_particle_cfg, &g_particle_heap_mgr,
                          SPARK_DEATH_PARTICLE_BLAST);

            ego_flash_init(&scene->flash, &g_effect_root);
            scene->flash.current.r = scene->flash.current.g = scene->flash.current.b = 96.0f;
            scene->flash.current.a = 128.0f;
            scene->flash.target.r = scene->flash.target.g = scene->flash.target.b = 0.0f;
            scene->flash.target.a = 128.0f;
            ego_flash_start_fade_and_detach(&scene->flash, 0.025f, 1);

            Ch_EffectSetEffectLevel((Chr *)scene->chr.chr, 0);
            scene->timer = 10;
            scene->state++;
        }
        break;

    case SPARK_DEATH_START_SMOKE:
        if (scene->timer <= 0) {
            ego_vec_init(&scene->smokeScale, &g_scene_root);
            scene->smokeScale.v.z = scene->smokeScale.v.y = scene->smokeScale.v.x = 1.0f;
            scene->smokeScale.v.w = 0.28f;
            ego_std_mat_init(&scene->smokeTransform, &g_scene_root, &g_root_mat, &scene->center.node, &g_root_rot,
                             &scene->smokeScale);
            ego_part_init(&scene->smoke, &g_effect_root, &scene->smokeTransform, g_particle_cfg, &g_particle_heap_mgr,
                          SPARK_DEATH_PARTICLE_SMOKE);

            scene->state = SPARK_DEATH_WAIT_FADE;
            goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;

    case SPARK_DEATH_WAIT_FADE:
        scene->state = SPARK_DEATH_FADE_ACTOR;
        scene->timer = 100;
    case SPARK_DEATH_FADE_ACTOR:
        if (scene->timer <= 0) {
            ego_chr_set_transparent(&scene->chr, 0.0f, 60);
            scene->timer = 90;
            scene->state++;
        }
        break;

    case SPARK_DEATH_STOP_TASKS:
        if (scene->timer <= 0) {
            scene->shower.state = EGO_SPARK_SHOWER_END;
            scene->drift.state = EGO_DRIFT_END;
            sceVu0CopyVector(&scene->blastPosition.v, &scene->center.node.v);
            scene->state = SPARK_DEATH_END;
            scene->glowTransform.n0 = &scene->blastPosition;
            scene->smokeTransform.n0 = &scene->blastPosition;
            goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;

    case SPARK_DEATH_END:
        if (scene->motion.state == EGO_SPARK_FINISHED && scene->shower.state == EGO_SPARK_FINISHED && scene->drift.state == EGO_SPARK_FINISHED) {
            ego_chr_detach(&scene->chr);
            ego_chr_restore(&scene->chr);
            ego_task_unlink(call->task);
        }
        break;
    }

    scene->timer--;
}
