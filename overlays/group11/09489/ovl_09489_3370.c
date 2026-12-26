/* Effect 09489 (Ultima Fury): scene task of the spell. After a first particle the map fades to black and everybody
 * except the targets disappears. Then one blast per hit goes off about every 86 frames with a screen flash, the first
 * at the centre of the targets, the others at random places around it; each blast (ovl_09489_30f0.c) applies damage
 * to all targets. At the end the hidden characters and the light come back. */
#include "ultima_fury_blast.h"
#include "ultima_fury_steps.h"
#include "ego_objects.h"
#include "vector_ops.h"
#include "ovl_resident.h"

extern struct Oef2Hdr *g_effect_oef2;
extern int g_effect_id, g_caster_id, g_target_count;
extern EgoPartRes *g_particle_cfg;
extern struct HeapMgr g_particle_heap_mgr;
extern u8 g_target_ids[];
extern EgoIVec g_root_rot;
extern EgoNode g_scene_root, g_effect_root;
extern EgoVec g_root_pos;
extern EgoSe g_intro_ses[2];
extern EgoTgts g_target_group;
extern ColorTransition g_screen_flash;
extern ModelLight g_bg_light;
extern EgoVec g_center_vecs[2];
extern EgoStdMat g_root_mat, g_center_part_mat;
extern EgoNdPart g_intro_parts[2];
extern void EgoFlash_free(void *);
extern int MsSetChrTransparent(int id, float f, int b);

static __inline__ void ego_flash_free(ColorTransition *flash)
{
    ColorTransition *arg = flash;
    EgoFlash_free(&arg);
}

#define START_POS &g_root_pos.v
#include "shared/calc_center_09150.inc.c"
#undef START_POS

static __inline__ void hide_bystander(EgoTgts *targets, UltimaFuryScene *scene, u8 *list)
{
    int j;

    for (j = 0; j < targets->count; j++) {
        if (targets->chrs[j].id == *list) {
            return;
        }
    }
    MsSetChrTransparent(*list, 0.0f, 15);
    scene->hidden[scene->hiddenCount] = *list;
    scene->hiddenCount++;
}

/* Lets everybody in the battle who is not a target fade out, and remembers them. */
static inline void hide_bystanders(EgoTgts *targets, UltimaFuryScene *s)
{
    int listCount;
    u8 *list;
    int k;

    s->hiddenCount = 0;
    list = MsGetBattleList(16, &listCount);
    for (k = 0; k < listCount; k++, list++) {
        hide_bystander(targets, s, list);
    }
}

/* Takes the number of blasts from the hits of the spell and marks all places for blasts as free. */
static inline void count_blasts(EgoTgts *targets, UltimaFuryScene *s)
{
    int unused; /* MsGetDamageInfo writes all three summaries here; only its hit count is used. */
    int k;

    s->remaining = MsGetDamageInfo(g_caster_id, targets->chrs[0].id, &unused, &unused, &unused);
    for (k = 5; k >= 0; k--)
        s->blasts[k].state = FURY_BLAST_FREE;
    s->emitted = 0;
    s->delay = 0;
}

/* The targets and their center, the first sound, the light of the map and the flash. */
static inline void start_scene(EgoTgts *targets)
{
    ego_tgts_init(targets, &g_scene_root, g_effect_id, 0, 1);
    ego_vec_init(&g_center_vecs[0], &g_scene_root);
    calc_center(&g_center_vecs[0].v.x);
    g_center_vecs[0].v.y -= 10.0f;
    ego_se_init(&g_intro_ses[0], &g_scene_root, &g_root_mat, &g_center_vecs[0], g_effect_oef2, FURY_SOUND_START);
    g_intro_ses[0].flags |= 6;
    ego_se_start(&g_intro_ses[0], 0);
    ego_bg_val_init(&g_bg_light, &g_effect_root);
    g_bg_light.currentColor[0] = g_bg_light.currentColor[1] = g_bg_light.currentColor[2] = g_bg_light.currentColor[3] = g_bg_light.color[0] = g_bg_light.color[1] = g_bg_light.color[2] = g_bg_light.color[3] = 1;
    ego_flash_init(&g_screen_flash, &g_effect_root);
}

/* Brings back everybody who was hidden. */
static inline void show_bystanders(UltimaFuryScene *s)
{
    int i;

    for (i = 0; i < s->hiddenCount; i++) {
        MsSetChrVisible(s->hidden[i], 1);
        MsSetChrTransparent(s->hidden[i], 1.0f, 15);
    }
}

void ultima_fury_scene_task(EgoTaskCall *call)
{
    UltimaFuryScene *s = call->context;
    EgoTgts *targets = &g_target_group;
    int j;
again:
    switch (s->state) {
    case FURY_SCENE_START:
        start_scene(targets);
        s->state = FURY_SCENE_START_PARTICLE;
        /* fall through */
    case FURY_SCENE_START_PARTICLE:
        ego_part_init(&g_intro_parts[0], &g_effect_root, &g_root_mat, g_particle_cfg,
                      &g_particle_heap_mgr, FURY_PARTICLE_START);
        s->frame = 0;
        s->state++;
        break;
    case FURY_SCENE_DARKEN:
        if (s->frame < 10)
            break;
        g_bg_light.color[0] = g_bg_light.color[1] = g_bg_light.color[2] = g_bg_light.factors[0] = g_bg_light.factors[1] = g_bg_light.factors[2] = g_bg_light.factors[3] = 0;
        ego_bg_val_start_fade(&g_bg_light, 0, 0.05f);
        hide_bystanders(targets, s);
        s->frame = 0;
        s->state++;
        break;
    case FURY_SCENE_HIDE_BYSTANDERS:
        if (s->frame < 40)
            break;
        {
            int k;
            for (k = 0; k < s->hiddenCount; k++)
                MsSetChrVisible(s->hidden[k], 0);
        }
        s->state = FURY_SCENE_CENTER_PARTICLE;
        goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
    case FURY_SCENE_CENTER_PARTICLE: {
        EgoVec *scale = &g_center_vecs[1];
        EgoStdMat *transform = &g_center_part_mat;
        EgoNdPart *particles = &g_intro_parts[1];
        ego_vec_init(scale, &g_scene_root);
        scale->v.z = scale->v.y = scale->v.x = 1.0f;
        scale->v.w = 0.56f;
        ego_std_mat_init(transform, &g_scene_root, &g_root_mat, &g_center_vecs[0], &g_root_rot, scale);
        ego_part_init(particles, &g_effect_root, &g_center_part_mat, g_particle_cfg,
                      &g_particle_heap_mgr, FURY_PARTICLE_CENTER);
        ego_se_init(&g_intro_ses[1], &g_scene_root, &g_center_part_mat, &g_root_pos, g_effect_oef2, FURY_SOUND_CENTER);
        ego_se_start(&g_intro_ses[1], 0);
        s->frame = 0;
        s->state++;
        break;
    }
    case FURY_SCENE_WAIT_BLASTS:
        if (s->frame >= 122) {
            s->state = FURY_SCENE_COUNT_BLASTS;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case FURY_SCENE_COUNT_BLASTS:
        count_blasts(targets, s);
        s->state++;
        /* fall through */
    case FURY_SCENE_BLASTS:
        if (s->delay-- > 0)
            break;
        /* FURY_SCENE_COUNT_BLASTS frees six slots. The spawn sequence cycles through the first five. */
        j = s->remaining % 5;
        if (s->blasts[j].state != FURY_BLAST_FREE)
            break;
        g_screen_flash.current.r = g_screen_flash.current.g = g_screen_flash.current.b = 255;
        g_screen_flash.current.a = 128;
        g_screen_flash.target.r = g_screen_flash.target.g = g_screen_flash.target.b = 0;
        g_screen_flash.target.a = 128;
        ego_flash_start_fade(&g_screen_flash, 0.05f, 1);
        {
            UltimaFuryBlast *blast = &s->blasts[j];
            EgoFloat4 *center = &g_center_vecs[0].v;
            float size = (frnd() - 0.99f) * 0.4f + 0.8f;
            ultima_fury_blast_start(blast, targets, center, s->emitted == 0, size);
        }
        s->remaining--;
        s->emitted++;
        if (s->remaining == 0) {
            MsEffectPlayEndMotion(g_effect_id);
            s->state = FURY_SCENE_BLASTS_DONE;
        } else {
            s->delay = 85;
        }
        break;
    case FURY_SCENE_BLASTS_DONE:
        s->state = FURY_SCENE_WAIT_MOTION;
        s->frame = 0;
        break;
    case FURY_SCENE_WAIT_MOTION:
        if (MsEffectCheckMotion(g_caster_id)) {
            MsEffectEndMotion(g_caster_id, 0);
            s->state++;
        }
        break;
    case FURY_SCENE_SHOW_BYSTANDERS:
        if (s->frame < 105)
            break;
        show_bystanders(s);
        s->frame = 0;
        s->state++;
        break;
    case FURY_SCENE_BRIGHTEN:
        if (s->frame < 15)
            break;
        g_bg_light.color[0] = g_bg_light.color[1] = g_bg_light.color[2] = g_bg_light.factors[0] = g_bg_light.factors[1] = g_bg_light.factors[2] = g_bg_light.factors[3] = 1;
        ego_bg_val_start_fade_with_threshold(&g_bg_light, 0, 0.05f, 1);
        ego_node_detach(&g_screen_flash.node);
        ego_flash_free(&g_screen_flash);
        s->state = FURY_SCENE_END;
        goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
    case FURY_SCENE_END:
        ego_task_unlink(call->task);
        break;
    }
    s->frame++;
}
