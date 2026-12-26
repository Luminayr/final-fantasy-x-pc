/* Effect 09526 (Jecht Beam): the scene task, run every frame by the Ego task queue. It dims the background light and
 * starts a particle effect with sound at a bone of the caster, aimed at the first target. After 25 frames it starts
 * the hit particles and their sound at the target, applies the damage and brings the light back. ovl_09526_2068.c
 * plays the second motion of the caster. */
#include "ffx/oef2.h"
struct Pool;
#include "ego_objects.h"
#include "p6_character_group.h"
#include "jecht_beam.h"
#include "ovl_resident.h"

/* Jecht Beam: a beam from the eyes of the caster to the first target. */

enum JechtBeamStep {
    JECHT_BEAM_SHOOT = 0,
    JECHT_BEAM_SET_DELAY = 10,
    JECHT_BEAM_WAIT_HIT = 11,
    JECHT_BEAM_END = 10000      /* when the caster has finished */
};

typedef struct JechtBeamScene {
    EgoTask task;
    u32 state;                  /* 0x018 */
    int frames;
    int timer;                  /* 0x020 */
    u8 pad024[0xC];
    EgoTgts targets;            /* 0x030 */
    EgoChr caster;              /* 0x570 */
    EgoVec targetPosition;      /* 0x610 */
    EgoVec scale;               /* 0x640 */
    EgoVec hitScale;            /* 0x670 */
    SceneTranslation eyes;      /* 0x6A0 */
    u8 pad6F0[0x50];
    EgoBoneMat head;            /* 0x740 */
    BeamSpan beam;              /* 0x8A0 */
    BeamSpan hit;               /* 0xA00 */
    EgoNdPart beamPart;         /* 0xB60 */
    EgoNdPart hitPart;          /* 0xC60 */
    EgoSe beamSe;               /* 0xD60 */
    EgoSe hitSe;                /* 0xD98 */
    BeamMotion motion;          /* 0xDD0 */
} JechtBeamScene;


extern struct Oef2Hdr *g_effect_oef2;
extern int g_caster_id;          /* the caster */
extern u8 g_target_ids[];           /* the target */
extern EgoVec g_root_pos;       /* default position */
extern EgoVec g_ego_unit_scale;       /* default scale */
extern EgoIVec g_root_rot;      /* default rotation */
extern EgoStdMat g_root_mat;    /* world */
extern EgoNode g_scene_root;      /* parent of the transforms */
extern EgoNode g_effect_root;      /* parent of the drawn objects */
extern ModelLight g_bg_light;
extern struct HeapMgr g_particle_heap_mgr;
extern EgoPartRes *g_particle_cfg;

extern void EgoTgts_init(void *);
extern void EgoTgts_restore(void *);
extern void EgoTgts_detach(void *);

static __inline__ void ego_tgts_init(EgoTgts *targets, EgoNode *parent, int sourceId, int context, u8 flags)
{
    EgoTgtsInit args;
    args.group = targets;
    args.parent = parent;
    args.sourceId = sourceId;
    args.context = context;
    args.flags = flags;
    EgoTgts_init(&args);
}

static __inline__ void ego_tgts_restore(EgoTgts *targets)
{
    EgoTgts *arg = targets;
    EgoTgts_restore(&arg);
}

static __inline__ void ego_tgts_detach(EgoTgts *targets)
{
    EgoTgts *arg = targets;
    EgoTgts_detach(&arg);
}

static __inline__ void ego_mov_mat_init(BeamSpan *span, EgoNode *parent, EgoVec *start, EgoVec *scale, EgoVec *end)
{
    BeamSpanInit args;
    args.span = span;
    args.parent = parent;
    args.start = start;
    args.scale = scale;
    args.end = end;
    EgoMovMat_init(&args);
}

void jecht_beam_scene_task(EgoTaskCall *call)
{
    EgoFloat4 unused; /* DEBT(PADDING): 16 bytes of the stack, nothing uses them */
    JechtBeamScene *scene = call->context;

top:
    switch (scene->state) {
    case JECHT_BEAM_SHOOT:
        ego_chr_init(&scene->caster, &g_scene_root, g_caster_id, 0);
        ego_tgts_init(&scene->targets, &g_scene_root, g_caster_id, 0, 0);
        ego_vec_init(&scene->targetPosition, &g_scene_root);
        ego_chr_get_optpos17(&scene->targets.slots[0].character, &scene->targetPosition.v);
        ego_bone_mat_init(&scene->head, &g_scene_root, &g_root_pos, &g_root_rot, &g_ego_unit_scale);
        scene->head.chr = scene->caster.chr;
        scene->head.bone = 12;
        ego_rt_pos2_init(&scene->eyes, &g_scene_root, &scene->head.base);
        if (MsGetMotionNum(g_caster_id) == 0x7A) {
            scene->eyes.translation[0] = 1.0f;
            scene->eyes.translation[1] = -0.2f;
            scene->eyes.translation[2] = 1.0f;
        } else {
            scene->eyes.translation[0] = 1.25f;
            scene->eyes.translation[1] = -0.2f;
            scene->eyes.translation[2] = -0.4f;
        }
        ego_vec_init(&scene->scale, &g_scene_root);
        scene->scale.v.z = scene->scale.v.y = scene->scale.v.x = 1.0f;
        scene->scale.v.w = 0.15f;
        ego_mov_mat_init(&scene->beam, &g_scene_root, &scene->eyes.node, &scene->scale, &scene->targetPosition);
        ego_part_init(&scene->beamPart, &g_effect_root, &scene->beam.base, g_particle_cfg, &g_particle_heap_mgr, 1);
        ego_bg_val_init(&g_bg_light, &g_effect_root);
        g_bg_light.factors[0] = g_bg_light.factors[1] = g_bg_light.factors[2] = g_bg_light.factors[3] = 0.5f;
        g_bg_light.color[0] = g_bg_light.color[1] = g_bg_light.color[2] = 0.5f;
        ego_bg_val_start_fade(&g_bg_light, 0, 0.025f);
        ego_se_init(&scene->beamSe, &g_scene_root, &g_root_mat, &scene->eyes.node, g_effect_oef2, 0);
        ego_se_start(&scene->beamSe, 0);
        jecht_beam_motion_start(&scene->motion, &scene->caster);
        scene->state = JECHT_BEAM_SET_DELAY;
        goto top; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
    case JECHT_BEAM_SET_DELAY:
        scene->timer = 25;
        scene->state = JECHT_BEAM_WAIT_HIT;
    case JECHT_BEAM_WAIT_HIT:
        if (scene->timer > 0) {
            break;
        }
        ego_vec_init(&scene->hitScale, &g_scene_root);
        scene->hitScale.v.z = scene->hitScale.v.y = scene->hitScale.v.x = 1.0f;
        scene->hitScale.v.w = 2.0400002f;
        ego_mov_mat_init(&scene->hit, &g_scene_root, &scene->targetPosition, &scene->hitScale, &scene->eyes.node);
        ego_part_init(&scene->hitPart, &g_effect_root, &scene->hit.base, g_particle_cfg, &g_particle_heap_mgr, 0);
        MsSetDamage(g_caster_id, g_target_ids[0], 0);
        ego_se_init(&scene->hitSe, &g_scene_root, &g_root_mat, &scene->targetPosition, g_effect_oef2, 1);
        ego_se_start(&scene->hitSe, 0);
        g_bg_light.currentAmbient[0] = g_bg_light.currentAmbient[1] = g_bg_light.currentAmbient[3] = 0.0f;
        g_bg_light.currentColor[0] = g_bg_light.currentColor[1] = 0.0f;
        g_bg_light.currentColor[2] = g_bg_light.currentAmbient[2] = 0.1f;
        g_bg_light.factors[0] = g_bg_light.factors[1] = g_bg_light.factors[2] = g_bg_light.factors[3] = 1.0f;
        g_bg_light.color[0] = g_bg_light.color[1] = g_bg_light.color[2] = 1.0f;
        ego_bg_val_start_fade_with_threshold(&g_bg_light, 0, 0.015f, 1.0f);
        scene->state = JECHT_BEAM_END;
        goto top; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
    case JECHT_BEAM_END:
        if (scene->motion.state == BEAM_MOTION_FINISHED) {
            ego_tgts_restore(&scene->targets);
            ego_tgts_detach(&scene->targets);
            ego_chr_detach(&scene->caster);
            ego_chr_restore(&scene->caster);
            ego_task_unlink(call->task);
        }
        break;
    }

    scene->timer--;
    scene->frames++;
}
