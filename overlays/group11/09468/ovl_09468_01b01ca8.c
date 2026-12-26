/* Effect 09468 (Sunburst; also the item Dark Matter): the task that drives the scene. It gives the camera the center
 * of the targets, fades the map to black, starts the particles there and makes every character that is not a target
 * transparent. The damage comes near the end, together with the return of the hidden characters; then the map gets
 * its light back. The other files are the particle node class EgoWotPart. */
/* Scene task of Sunburst. It starts the target group, centres the
 * camera on the selected targets, darkens the map, hides every battle character that
 * is not a target, plays the second sound and brings the light of the map back.
 */
#include "ovl_09468_node.h"
#include "ego_objects.h"
#include "ego_tgts.h"
#include "vector_ops.h"
#include "ovl_resident.h"

/* Steps of the scene, in the order in which they run. `frame` counts from the start of the step. */
enum SunburstStep {
    SUNBURST_SETUP = 0,
    SUNBURST_DARKEN = 70,       /* and starts the particle */
    SUNBURST_HIDE_OTHERS = 71,
    SUNBURST_OTHERS_HIDDEN = 72,
    SUNBURST_WAIT_SOUND = 80,
    SUNBURST_PLAY_SOUND = 81,
    SUNBURST_WAIT_DAMAGE = 60,
    SUNBURST_DAMAGE = 61,       /* and shows the others again */
    SUNBURST_BRIGHTEN = 62,
    SUNBURST_END = 10000
};

typedef struct {
    EgoTask task;
    u32 state;
    int frame;
    u8 pad20[8];
    u16 hidden[32], hiddenCount; /* 0x28; battle characters that are not targets */
    EgoSe sounds[2];            /* 0x6C */
} SunburstScene;

extern EgoTgts g_target_group;
extern int g_effect_id, g_caster_id, g_target_count;
extern u8 g_target_ids[];
extern EgoIVec g_root_rot;
extern EgoStdMat g_root_mat;
extern EgoNode g_scene_root, g_effect_root;
extern EgoStdMat g_wot_part_mat;
extern EgoWotPart g_wot_part;
extern struct HeapMgr g_particle_heap_mgr;
extern struct Oef2Hdr *g_effect_oef2;
extern EgoPartRes *g_particle_cfg;
extern float g_root_pos_vec[];
extern EgoVec g_center_pos_scale_vecs[2];       /* centre of the targets, scale of the particle */
extern float g_center_pos_vec[];                /* g_center_pos_scale_vecs[0].v */
extern ModelLight g_bg_light;
extern s32 Sg_EnFocus(int);
extern int MsSetChrTransparent(int id, float f, int b);
extern void EgoWotPart_init(void *);

static __inline__ void ego_wot_part_init(EgoWotPart *part, EgoNode *parent, EgoStdMat *transform, EgoPartRes *res,
                                         struct HeapMgr *heap, int index)
{
    EgoWotPartInit args;
    args.part = part;
    args.parent = parent;
    args.transform = transform;
    args.res = res;
    args.heap = heap;
    args.index = index;
    EgoWotPart_init(&args);
}

/* Like ego_vec_init, but the parent is stored first. */
static __inline__ void ego_vec_init_parent_first(EgoVec *vec, EgoNode *parent)
{
    struct { EgoVec *vec; EgoNode *parent; } args;
    args.parent = parent;
    args.vec = vec;
    EgoVec_init(&args);
}

#define START_POS g_root_pos_vec
#include "shared/calc_center_09150.inc.c"
#undef START_POS

/* Hides a battle character that is not a target, and remembers it for the end of the scene. */
static __inline__ void hide_other(SunburstScene *scene, EgoTgts *targets, u8 *id)
{
    int j;

    for (j = 0; j < targets->count; j++) {
        if (targets->chrs[j].id == *id) {
            return;
        }
    }
    MsSetChrTransparent(*id, 0.0f, 25);
    scene->hidden[scene->hiddenCount] = *id;
    scene->hiddenCount++;
}

void sunburst_scene_task(EgoTaskCall *call)
{
    EgoTgts *targets = &g_target_group;
    SunburstScene *scene = call->context;
    int i;
dispatch:
    switch (scene->state) {
    case SUNBURST_SETUP: {
        EgoVec *center;

        op_wot_triger(1);
        Sg_EnFocus(0);
        center = &g_center_pos_scale_vecs[0];
        ego_tgts_init(targets, &g_scene_root, g_effect_id, 0, 1);
        ego_vec_init_parent_first(center, &g_scene_root);
        calc_center(g_center_pos_vec);
        g_center_pos_scale_vecs[0].v.y -= 10.0f;
        MsEffectSetCameraBufFloat(0, g_center_pos_scale_vecs[0].v.x);
        MsEffectSetCameraBufFloat(1, g_center_pos_scale_vecs[0].v.y);
        MsEffectSetCameraBufFloat(2, g_center_pos_scale_vecs[0].v.z);
        ego_bg_val_init(&g_bg_light, &g_effect_root);
        g_bg_light.currentColor[0] = g_bg_light.currentColor[1] = g_bg_light.currentColor[2] = g_bg_light.currentColor[3] =
            g_bg_light.color[0] = g_bg_light.color[1] = g_bg_light.color[2] = g_bg_light.color[3] = 1.0f;
        ego_se_init(&scene->sounds[0], &g_scene_root, &g_root_mat, &g_center_pos_scale_vecs[0], g_effect_oef2, 0);
        ego_se_start(&scene->sounds[0], 0);
        scene->state = SUNBURST_DARKEN;
    }
        /* fallthrough */
    case SUNBURST_DARKEN: {
        EgoWotPart *part = &g_wot_part;
        EgoVec *scale = &g_center_pos_scale_vecs[1];

        ego_vec_init(scale, &g_scene_root);
        scale->v.x = 1.0f;
        scale->v.y = 1.0f;
        scale->v.z = 1.0f;
        scale->v.w = 0.56f;
        ego_std_mat_init(&g_wot_part_mat, &g_scene_root, &g_root_mat, &g_center_pos_scale_vecs[0], &g_root_rot, scale);
        ego_wot_part_init(part, &g_effect_root, &g_wot_part_mat, g_particle_cfg, &g_particle_heap_mgr, 0);
        ego_bg_val_set_level(&g_bg_light, 0.0f);
        ego_bg_val_start_fade(&g_bg_light, 0, 0.0133333337f);
        scene->state++;
        scene->frame = 0;
        break;
    }
    case SUNBURST_HIDE_OTHERS:
        if (scene->frame >= 50) {
            int listCount;
            u8 *list;
            int k;
            scene->hiddenCount = 0;
            list = MsGetBattleList(BATTLE_LIST_ALL, &listCount);
            for (k = 0; k < listCount; k++, list++) {
                hide_other(scene, targets, list);
            }
            scene->state++;
            scene->frame = 0;
        }
        break;
    case SUNBURST_OTHERS_HIDDEN:
        if (scene->frame >= 4) {
            scene->state = SUNBURST_WAIT_SOUND;
            goto dispatch; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case SUNBURST_WAIT_SOUND:
        scene->state = SUNBURST_PLAY_SOUND;
        scene->frame = 0;
        break;
    case SUNBURST_PLAY_SOUND:
        if (scene->frame >= 82) {
            ego_se_init(&scene->sounds[1], &g_scene_root, &g_root_mat, &g_center_pos_scale_vecs[0], g_effect_oef2, 1);
            ego_se_start(&scene->sounds[1], 0);
            scene->state = SUNBURST_WAIT_DAMAGE;
            goto dispatch; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case SUNBURST_WAIT_DAMAGE:
        scene->state = SUNBURST_DAMAGE;
        scene->frame = 0;
        break;
    case SUNBURST_DAMAGE:
        if (scene->frame >= 80) {
            for (i = 0; i < scene->hiddenCount; i++)
                MsSetChrTransparent(scene->hidden[i], 1.0f, 15);
            MsSetDamage(g_caster_id, -5, 0);
            scene->state++;
            scene->frame = 0;
        }
        break;
    case SUNBURST_BRIGHTEN:
        if (scene->frame >= 15) {
            ego_bg_val_set_level(&g_bg_light, 1.0f);
            ego_bg_val_start_fade_with_threshold(&g_bg_light, 0, 0.05f, 1.0f);
            scene->state = SUNBURST_END;
            goto dispatch; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case SUNBURST_END:
        op_wot_triger(0);
        ego_task_unlink(call->task);
        break;
    }
    scene->frame++;
}
