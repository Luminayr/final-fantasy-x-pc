/* Effect 09617 (Triumphant Grasp): the task that directs the attack on one target. It starts the motions of the
 * caster and a second task that binds the target to a bone of the caster, then throws it to its battle position. This
 * task adds the particles at the head and at that bone. MsSetDamage is called at the last burst at the bone and again
 * when the target lands. */
#include "triumphant_grasp.h"
#include "triumphant_grasp_steps.h"
#include "ovl_resident.h"
#include "externs.h"

extern EgoVec g_root_pos;               /* no offset */
extern EgoVec g_ego_unit_scale;               /* scale 1 */

extern void EgoChrDraw_init(void *);
extern void EgoChrDraw_mark_done(void *);
extern void EgoOptpos_init(void *);
extern void EgoRtPos2_init(void *);

/* Draws a character among the particles, with `alpha`. */
static __inline__ void ego_chr_draw_init(EgoChrDraw *obj, EgoNode *parent, EgoChr *chr, int alpha) {
    struct { EgoChrDraw *obj; EgoNode *parent; EgoChr *chr; int alpha; } m;
    m.obj = obj;
    m.parent = parent;
    m.chr = chr;
    m.alpha = alpha;
    EgoChrDraw_init(&m);
}

static __inline__ void ego_chr_draw_mark_done(EgoChrDraw *obj) {
    EgoChrDraw *object = obj;
    EgoChrDraw_mark_done(&object);
}

/* Numbers of the marked points of a model (Ch_OptposGet). */
enum ChrOptPoint { CHR_OPT_POINT_BODY = 17 };

/* Position that follows a marked point of a model. */
static __inline__ void ego_optpos_init(EgoVec *position, EgoNode *parent, Chr *chr, enum ChrOptPoint point) {
    struct { EgoVec *position; EgoNode *parent; Chr *chr; enum ChrOptPoint point; } m;
    m.position = position;
    m.parent = parent;
    m.chr = chr;
    m.point = point;
    EgoOptpos_init(&m);
}

static __inline__ void ego_offset_position_init(GraspOffsetPosition *position, EgoNode *parent, EgoStdMat *mat) {
    struct { GraspOffsetPosition *position; EgoNode *parent; EgoStdMat *mat; } m;
    m.position = position;
    m.parent = parent;
    m.mat = mat;
    EgoRtPos2_init(&m);
}

void triumphant_grasp_scene_task(EgoTaskCall *call) {
    EgoFloat4 color;
    GraspScene *scene = call->context;

retry:
    switch (scene->state) {
        case GRASP_SCENE_START:
            ego_chr_init(&scene->caster, &g_scene_root, g_caster_id, 0);
            ego_chr_init(&scene->target, &g_scene_root, g_target_ids[0], 0);
            ego_chr_draw_init(&scene->targetDraw, &g_effect_root, &scene->target, 255);

            ego_bone_mat_init(&scene->hand, &g_scene_root, &g_root_pos, &g_root_rot, &g_ego_unit_scale);
            scene->hand.chr = scene->caster.chr;
            scene->hand.bone = 70;
            ego_optpos_init(&scene->soundPosition, &g_scene_root, (Chr *)scene->target.chr, CHR_OPT_POINT_BODY);

            triumphant_grasp_caster_motion_start(&scene->motion, &scene->caster);
            triumphant_grasp_grab_start(&scene->grab, &scene->target, &scene->caster, &scene->hand);

            ego_se_init(&scene->sound, &g_scene_root, &g_root_mat, &scene->soundPosition, g_effect_oef2,
                        GRASP_SE_START);
            ego_se_start(&scene->sound, 0);
            scene->state = GRASP_SCENE_WAIT_EYES;
            break;
        case GRASP_SCENE_WAIT_EYES:
            ego_chr_set_draw_situation(&scene->target, 255);
            scene->timer = 50;
            scene->state++;
            /* fallthrough */
        case GRASP_SCENE_START_EYES:
            if (scene->timer <= 0) {
                ego_bone_mat_init(&scene->head, &g_scene_root, &g_root_pos, &g_root_rot, &g_ego_unit_scale);
                scene->head.chr = scene->caster.chr;
                scene->head.bone = 12;

                ego_offset_position_init(&scene->eyePositions[0], &g_scene_root, &scene->head.base);
                scene->eyePositions[0].offset.x = 1.65f;
                scene->eyePositions[0].offset.y = -0.14f;
                scene->eyePositions[0].offset.z = -0.4f;
                ego_offset_position_init(&scene->eyePositions[1], &g_scene_root, &scene->head.base);
                scene->eyePositions[1].offset.x = 1.65f;
                scene->eyePositions[1].offset.y = -0.14f;
                scene->eyePositions[1].offset.z = 0.4f;

                ego_vec_init(&scene->eyeScale, &g_scene_root);
                scene->eyeScale.v.x = 1.0f;
                scene->eyeScale.v.y = 1.0f;
                scene->eyeScale.v.z = 1.0f;
                scene->eyeScale.v.w = 0.7f;
                ego_std_mat_init(&scene->eyeTransforms[0], &g_scene_root, &g_root_mat, &scene->eyePositions[0].position,
                                 &g_root_rot, &scene->eyeScale);
                ego_part_init(&scene->eyes[0], &g_effect_root, &scene->eyeTransforms[0], g_particle_cfg,
                              &g_particle_heap_mgr, GRASP_PARTICLE_EYE);
                ego_std_mat_init(&scene->eyeTransforms[1], &g_scene_root, &g_root_mat, &scene->eyePositions[1].position,
                                 &g_root_rot, &scene->eyeScale);
                ego_part_init(&scene->eyes[1], &g_effect_root, &scene->eyeTransforms[1], g_particle_cfg,
                              &g_particle_heap_mgr, GRASP_PARTICLE_EYE);

                scene->state = GRASP_SCENE_WAIT_PALM;
                goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
            }
            break;
        case GRASP_SCENE_WAIT_PALM:
            scene->timer = 10;
            scene->state = GRASP_SCENE_START_PALM;
            /* fallthrough */
        case GRASP_SCENE_START_PALM:
            if (scene->timer <= 0) {
                ego_vec_init(&scene->palmPosition, &g_scene_root);
                scene->palmPosition.v.x = 12.0f;
                scene->palmPosition.v.y = -3.0f;
                scene->palmPosition.v.z = -3.0f;
                scene->palmPosition.v.w = 1.0f;
                ego_vec_init(&scene->palmScale, &g_scene_root);
                scene->palmScale.v.x = 1.0f;
                scene->palmScale.v.y = 1.0f;
                scene->palmScale.v.z = 1.0f;
                scene->palmScale.v.w = 0.08f;
                ego_std_mat_init(&scene->palmTransform, &g_scene_root, &scene->hand.base, &scene->palmPosition,
                                 &g_root_rot, &scene->palmScale);
                ego_part_init(&scene->palm, &g_effect_root, &scene->palmTransform, g_particle_cfg, &g_particle_heap_mgr,
                              GRASP_PARTICLE_PALM);

                scene->state = GRASP_SCENE_WAIT_GROW;
                goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
            }
            break;
        case GRASP_SCENE_WAIT_GROW:
            scene->timer = 14;
            scene->state = GRASP_SCENE_START_GROW;
            /* fallthrough */
        case GRASP_SCENE_START_GROW:
            if (scene->timer <= 0) {
                triumphant_grasp_scale_start(&scene->grow, &scene->hand.base, &scene->palmPosition);
                scene->state = GRASP_SCENE_WAIT_BLAST;
                goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
            }
            break;
        case GRASP_SCENE_WAIT_BLAST:
            scene->timer = 147;
            scene->state = GRASP_SCENE_START_BLAST;
            /* fallthrough */
        case GRASP_SCENE_START_BLAST:
            if (scene->timer <= 0) {
                ego_vec_init(&scene->blastScale, &g_scene_root);
                scene->blastScale.v.x = 1.0f;
                scene->blastScale.v.y = 1.0f;
                scene->blastScale.v.z = 1.0f;
                scene->blastScale.v.w = 0.17f;
                ego_std_mat_init(&scene->blastTransform, &g_scene_root, &scene->hand.base, &scene->palmPosition,
                                 &g_root_rot, &scene->blastScale);
                ego_part_init(&scene->blast, &g_effect_root, &scene->blastTransform, g_particle_cfg,
                              &g_particle_heap_mgr, GRASP_PARTICLE_BLAST);

                color.x = 0.0f;
                color.y = 0.0f;
                color.z = 0.0f;
                color.w = 0.0f;
                ego_part_start_color_fade(&scene->palm, &color, 20);

                scene->timer = 10;
                scene->state++;
            }
            break;
        case GRASP_SCENE_DAMAGE:
            if (scene->timer <= 0) {
                MsSetDamage(g_caster_id, g_target_ids[0], 4);
                scene->state++;
            }
            break;
        case GRASP_SCENE_PALM_FADES:
            if ((scene->palm.flags & 1) == 0) {
                ego_part_free(&scene->palm);
                ego_part_stop(&scene->palm);
                scene->state = GRASP_SCENE_WAIT_GRAB;
                goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
            }
            break;
        case GRASP_SCENE_WAIT_GRAB:
            if (scene->grab.state == GRASP_GRAB_DONE) {
                ego_chr_draw_mark_done(&scene->targetDraw);
                scene->state++;
            }
            break;
        case GRASP_SCENE_WAIT_CASTER:
            if (scene->motion.state == GRASP_CASTER_DONE) {
                ego_chr_detach(&scene->caster);
                ego_chr_restore(&scene->caster);
                ego_task_unlink(call->task);
            }
            break;
    }
    scene->timer--;
    scene->frame++;
}
