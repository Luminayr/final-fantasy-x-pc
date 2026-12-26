/* Effect 09614 (Summon): the task that directs the scene, started by dark_ixion_summon_init. The caster is hidden at
 * the start; the task plays its motions and adds particles, sounds, white flashes, blur and pad vibration. It chooses
 * each camera shot by writing the state of the camera task in ovl_09614_b6f8.c. Most of the data is the same as in
 * 09114 and in Aerospark (09641). Dark Ixion is the caster, the visible character is the first target. */
#include "../../ego_scene_calls.h"
#include "../../ego_chr_draw.h"
#include "../../directional_sprite_emitter.h"
#include "ixion_summon_steps.h"
#include "dark_ixion_work.h"
#include "ovl_resident.h"
#include "ffx/oef2.h"

extern struct Oef2Hdr *g_effect_oef2;  /* resources of the effect */
extern PartCallback g_debris_particle_callbacks[];
extern int g_caster_part_bones[];        /* bones of Dark Ixion that get a particle */
extern int g_caster_id;          /* Dark Ixion */
extern u8 g_target_ids;           /* the visible character */
extern EgoVec g_root_pos;       /* position 0 */
extern EgoVec g_ego_unit_scale;       /* scale 1 */
extern EgoIVec g_root_rot;      /* rotation 0 */
extern EgoStdMat g_root_mat;    /* world */
extern u8 g_ego_visit_mark;           /* mark of the current pass */
extern EgoNode g_scene_root;      /* parent of the positions, matrices and sounds */
extern EgoNode g_effect_root;      /* parent of the light, blur, flash and particles */
extern BlurNode g_target_blur;
extern EgoChrDraw g_caster_chr_draw;
extern EgoBoneMat g_caster_bone_mat;
extern ModelLight g_bg_light;
extern ColorTransition g_scene_flash;
extern EgoChr g_target_ego_chr[];     /* 0: the visible character, 1: Dark Ixion */
extern SceneTranslation g_offset_positions[];
extern EgoVec g_scene_vecs[];
extern EgoIVec g_scene_rots[];
extern EgoStdMat g_scene_mats[];
extern EgoNdPart g_scene_parts[];
extern EgoAncBldDirectional g_sprite_burst;
extern EgoSe g_scene_ses[];
extern CameraWork g_camera_task;
extern struct HeapMgr g_particle_heap_mgr;
extern EgoPartRes *g_particle_cfg;

extern void op_et_bindeff(Chr *);
extern int op_oef2_tex_clut_cue_check(int);
extern void Ch_MotionSetHokan(Chr *, int);
extern int MsEffectCheckMotion(int);
extern void EgdBlur2_free(void *);      /* empty in retail, name from its use only */
extern void EgoAncBld_init_directional(void *);
extern void EgoChr_get_center_pos(void *);
extern void EgoChr_set_gravity(void *);
extern void EgoFlash_start_fade(void *);
extern void EgoNdPart_set_active(void *);
extern void EgoThTgt_clear_active(void *);

static __inline__ void ego_blur_clear_active(BlurNode *blur)
{
    BlurNode *message = blur;
    EgoThTgt_clear_active(&message);
}

/* Sprites that leave `origin` along `velocity`. The library replaces storage, capacity and stride by its own. */
static __inline__ void ego_anc_bld_init_directional(EgoAncBldDirectional *sprites, EgoNode *parent,
                                                    SpriteParticle *storage, u16 capacity, u16 stride,
                                                    EgoFloat4 *origin, EgoFloat4 *velocity)
{
    EgoAncBldDirectionalInit m;
    m.object = sprites;
    m.parent = parent;
    m.storage = storage;
    m.capacity = capacity;
    m.stride = stride;
    m.origin = origin;
    m.velocity = velocity;
    EgoAncBld_init_directional(&m);
}

static __inline__ void ego_chr_get_center_pos(EgoChr *chr, EgoFloat4 *out)
{
    EgoChrQuery message;
    message.chr = chr;
    message.out = out;
    EgoChr_get_center_pos(&message);
}

static __inline__ void ego_chr_set_gravity(EgoChr *chr, int gravity)
{
    struct { EgoChr *chr; int gravity; } message;
    message.chr = chr;
    message.gravity = gravity;
    EgoChr_set_gravity(&message);
}

static __inline__ void ego_part_set_active(EgoNdPart *part, int active)
{
    EgoPartControl message;
    message.obj = part;
    message.val = active;
    EgoNdPart_set_active(&message);
}

/* As ego_part_set_delay of ego_init.h, but here retail stores the value first. */
static __inline__ void ego_part_delay(EgoNdPart *part, int delay)
{
    EgoPartControl message;
    message.val = delay;
    message.obj = part;
    EgoNdPart_set_delay_thunk(&message);
}

/* The value that the light of the battle map fades to. */
static __inline__ void set_scene_light(float value)
{
    g_bg_light.factors[0] = g_bg_light.factors[1] = g_bg_light.factors[2] = g_bg_light.factors[3] = value;
    g_bg_light.color[0] = g_bg_light.color[1] = g_bg_light.color[2] = value;
}

static __inline__ void end_part(EgoNdPart *part)
{
    ego_part_free(part);
    ego_part_stop(part);
}

void dark_ixion_summon_scene_task(EgoTaskCall *call)
{
    EgoFloat4 matrix[4];
    EgoFloat4 position;
    EgoFloat4 vector;           /* DEBT(PADDING): nothing uses it, but the frame has its 16 bytes */
    s32 i;
    SceneWork *work = call->context;
    EgoNdPart *targetPart = &g_scene_parts[1];
    EgoChr *caster = &g_target_ego_chr[1];
    EgoChrDraw *chrDraw = &g_caster_chr_draw;
    EgoVec *groundPosition = &g_scene_vecs[9];
    EgoChr *target = &g_target_ego_chr[0];
    EgoIVec *casterAngles = &g_scene_rots[3];
    EgoNdPart *casterPart = &g_scene_parts[7];
    EgoStdMat *targetMat = &g_scene_mats[3];
    SceneTranslation *focus = &g_offset_positions[1];
    EgoNdPart *trailPart = &g_scene_parts[3];
    ColorTransition *flash = &g_scene_flash;
    EgoIVec *targetAngles = &g_scene_rots[0];
    EgoStdMat *partMat = &g_scene_mats[0];

loop:
    switch (work->state) {
    case IXION_SCENE_START:
        TkSetVibrateStream(7, 0, op_oef2_a_get(g_effect_oef2, OEF2_TABLE_VIBRATIONS, 0));
        ego_rt_pos2_init(&g_offset_positions[0], &g_scene_root, targetMat);
        g_offset_positions[0].translation[0] = 0.0f;
        g_offset_positions[0].translation[1] = -50.0f;
        g_offset_positions[0].translation[2] = 70.0f;
        {
            EgoFloat4 unused; /* DEBT(PADDING): 16 bytes of the stack, nothing uses them */

            ego_se_init(&g_scene_ses[0], &g_scene_root, &g_root_mat, &g_root_pos, g_effect_oef2, 0);
        }
        g_scene_ses[0].flags |= 6;
        ego_se_start(&g_scene_ses[0], 0);
        ego_bg_val_init(&g_bg_light, &g_effect_root);
        work->state = IXION_SCENE_DARKEN;
        /* fallthrough */
    case IXION_SCENE_DARKEN:
        set_scene_light(0.5f);
        ego_bg_val_start_fade(&g_bg_light, 0, 0.02f);
        work->state++;
        break;
    case 11:
        work->stateFrames = 0;
        work->state = IXION_SCENE_PLACE_CHR;
        break;
    case IXION_SCENE_PLACE_CHR:
        if (work->stateFrames >= 10) {
            {
                EgoVec *casterPosition = &g_scene_vecs[9];
                EgoVec *scale = &g_scene_vecs[10];
                EgoIVec *angles = &g_scene_rots[3];
                EgoStdMat *mat = &g_scene_mats[4];
                SceneTranslation *start = &g_offset_positions[0];
                EgoFloat4 unused; /* DEBT(PADDING): 16 bytes of the stack, nothing uses them */

                ego_vec_init(casterPosition, &g_scene_root);
                casterPosition->v.x = start->translation[0];
                casterPosition->v.y = start->translation[1] + 5.0f;
                casterPosition->v.z = start->translation[2] + 45.0f;
                casterPosition->v.w = 1.0f;
                ego_ivec_init(angles, &g_scene_root);
                angles->v.x = -0x1800;
                angles->v.y = 0;
                angles->v.z = 0;
                ego_vec_init(scale, &g_scene_root);
                ego_std_mat_init(mat, &g_scene_root, targetMat, casterPosition, angles, scale);

                ego_chr_init(caster, &g_scene_root, g_caster_id, 0);
                ego_chr_set_org_mtx(caster, mat);
                ego_chr_play_motion(caster, 176);
                ego_chr_set_draw_situation(caster, 0xFF);
                ego_chr_set_draw_en_effect(caster, 0);
                ego_chr_get_scale(caster, &scale->v);
            }
            {
                EgoVec *center = &g_scene_vecs[0];
                EgoVec *scale = &g_scene_vecs[1];
                EgoNdPart *part = &g_scene_parts[0];

                ego_vec_init(center, &g_scene_root);
                ego_chr_get_center_pos(target, &center->v);
                center->v.y -= 5.0f;
                center->v.w = 1.0f;
                position.x = 0.0f;
                position.y = 0.0f;
                position.z = 0.0f;
                position.w = 1.0f;
                sceVu0CopyMatrix(matrix, targetMat->mA0);
                sceVu0CopyVector(&matrix[3], &g_root_pos.v);
                sceVu0ApplyMatrix(&position, matrix, &position);
                center->v.x += position.x;
                center->v.z += position.z;
                ego_vec_init(scale, &g_scene_root);
                scale->v.x = 1.0f;
                scale->v.y = 1.0f;
                scale->v.z = 1.0f;
                scale->v.w = 0.175f;
                ego_std_mat_init(partMat, &g_scene_root, &g_root_mat, center, targetAngles, scale);
                partMat->order = 1;
                ego_part_init(part, &g_effect_root, partMat, g_particle_cfg, &g_particle_heap_mgr, 0);
            }
            work->stateFrames = 0;
            work->state = IXION_SCENE_START_FLASH_SHOT;
        }
        break;
    case IXION_SCENE_START_FLASH_SHOT:
        if (work->stateFrames >= 80) {
            EgoVec *targetPosition = &g_scene_vecs[2];
            EgoVec *scale = &g_scene_vecs[3];
            EgoStdMat *mat = &g_scene_mats[1];
            EgoNdPart *part = &g_scene_parts[1];

            g_camera_task.state = IXION_CAMERA_FLASH;
            ego_vec_init(targetPosition, &g_scene_root);
            ego_chr_get_pos(target, &targetPosition->v);
            targetPosition->v.y -= 3.0f;
            targetPosition->v.w = 1.0f;
            ego_vec_init(scale, &g_scene_root);
            scale->v.x = scale->v.y = scale->v.z = 1.0f;
            scale->v.w = 0.35f;
            ego_std_mat_init(mat, &g_scene_root, &g_root_mat, targetPosition, targetAngles, scale);
            mat->order = 1;
            ego_part_init(part, &g_effect_root, mat, g_particle_cfg, &g_particle_heap_mgr, 1);
            ego_se_init(&g_scene_ses[1], &g_scene_root, mat, &g_root_pos, g_effect_oef2, 1);
            ego_se_start(&g_scene_ses[1], 0);
            work->stateFrames = 0;
            work->state++;
        }
        break;
    case 31:
        if (work->stateFrames >= 80) {
            work->state = IXION_SCENE_START_BLUR;
        }
        break;
    case IXION_SCENE_START_BLUR:
        if (work->stateFrames >= 90) {
            EgoVec *center = &g_scene_vecs[0];
            BlurNode *blur = &g_target_blur;

            ego_blur_init(blur, &g_effect_root, center, &g_root_mat);
            initBlurFade(blur);
            ego_blur_start_fade(blur, 0, 0.05f, 0.05f);
            work->state = IXION_SCENE_FLASH;
        }
        break;
    case IXION_SCENE_FLASH:
        if (work->stateFrames >= 117) {
            ego_flash_init(flash, &g_effect_root);
            flash->current.r = flash->current.g = flash->current.b = 0.0f;
            flash->current.a = 128.0f;
            flash->target.r = flash->target.g = flash->target.b = 255.0f;
            flash->target.a = 128.0f;
            ego_flash_start_fade(flash, 0.125f, 1);
            work->stateFrames = 0;
            work->state++;
        }
        break;
    case 61:
        if (work->stateFrames >= 7) {
            {
                EgoBoneMat *boneMat = &g_caster_bone_mat;

                ego_bone_mat_init(boneMat, &g_scene_root, &g_root_pos, &g_root_rot, &g_ego_unit_scale);
                boneMat->bone = IXION_FOCUS_BONE;
                boneMat->chr = caster->chr;
                ego_rt_pos2_init(focus, &g_scene_root, &boneMat->base);
                focus->translation[0] = 0.5f;
                focus->translation[1] = 5.0f;
                focus->translation[2] = 0.0f;
            }
            ego_chr_draw_init_simple(chrDraw, &g_effect_root, 255);
            {
                EgoVec *offset = &g_scene_vecs[6];
                EgoVec *scale = &g_scene_vecs[7];
                EgoNdPart *part = &g_scene_parts[3];
                EgoIVec *angles = &g_scene_rots[1];
                EgoStdMat *mat = &g_scene_mats[5];
                EgoStdMat *parentMat = &g_scene_mats[1];
                EgoNdPart *lastPart = &g_scene_parts[8];

                ego_vec_init(offset, &g_scene_root);
                offset->v.x = 0.0f;
                offset->v.y = 0.0f;
                offset->v.z = 5.0f;
                offset->v.w = 1.0f;
                ego_ivec_init(angles, &g_scene_root);
                angles->v.x = 0x4000;
                angles->v.y = 0;
                angles->v.z = 0;
                ego_vec_init(scale, &g_scene_root);
                scale->v.x = 1.0f;
                scale->v.y = 1.0f;
                scale->v.z = 1.0f;
                scale->v.w = 1.08f;
                ego_std_mat_init(mat, &g_scene_root, parentMat, offset, angles, scale);
                mat->order = 1;
                ego_part_init(part, &g_effect_root, mat, g_particle_cfg, &g_particle_heap_mgr, 7);
                part->partCallbacks = g_debris_particle_callbacks;
                ego_part_delay(part, 33);
                parentMat->n0 = &g_offset_positions[0].node;
                parentMat->n1 = targetAngles;
                parentMat->n2->v.w = 0.126f;
                ego_std_mat_visit(parentMat, g_ego_visit_mark);
                ego_part_init(lastPart, &g_effect_root, parentMat, g_particle_cfg, &g_particle_heap_mgr, 4);
            }
            g_camera_task.state = IXION_CAMERA_BONE_SHOT;
            work->state++;
        }
        break;
    case IXION_SCENE_FLASH_FADES:
        if (work->stateFrames >= 8) {
            flash->current.r = flash->current.g = flash->current.b = 255.0f;
            flash->current.a = 128.0f;
            flash->target.r = flash->target.g = flash->target.b = 0.0f;
            flash->target.a = 128.0f;
            ego_flash_start_fade(flash, 0.05f, 1);
            ego_blur_clear_active(&g_target_blur);
            {
                SceneTranslation *start = &g_offset_positions[0];

                ego_se_init(&g_scene_ses[2], &g_scene_root, &g_root_mat, &start->node, g_effect_oef2, 2);
            }
            ego_se_start(&g_scene_ses[2], 0);
            ego_part_free(&g_scene_parts[0]);
            work->stateFrames = 0;
            work->state = IXION_SCENE_START_TURN_SHOT;
            goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case IXION_SCENE_START_TURN_SHOT:
        work->state++;
        /* fallthrough */
    case IXION_SCENE_LOAD_TEXTURES:
        work->stateFrames = 0;
        work->state++;
        /* fallthrough */
    case IXION_SCENE_START_ARC:
        work->state = IXION_SCENE_WAIT_TEXTURES;
        goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
    case IXION_SCENE_WAIT_TEXTURES:
        if (op_oef2_tex_clut_cue_check(OEF2_USER_EGO) == 0) {
            work->state++;
            goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case 41:
        work->stateFrames = 0;
        work->state = IXION_SCENE_BIND_EFFECT;
        goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
    case IXION_SCENE_BIND_EFFECT:
        if (work->stateFrames >= 34) {
            op_et_bindeff((Chr *)caster->chr);
            work->state++;
        }
        break;
    case IXION_SCENE_SHOW_CHR:
        ego_chr_set_hide(caster, 0);
        ego_chr_set_draw_en_effect(caster, 1);
        work->speedZ = 1.0f;
        work->speedY = 0.01f;
        work->state++;
        break;
    case 72:
        work->state++;
        /* fallthrough */
    case IXION_SCENE_CHR_SLOWS_DOWN: {
        EgoVec *casterPosition = &g_scene_vecs[9];

        work->speedZ *= 0.95f;
        casterPosition->v.z -= work->speedZ;
        if (work->stateFrames >= 116) {
            work->stateFrames = 0;
            work->state = IXION_SCENE_RISE_SHOT;
        }
        break;
    }
    case IXION_SCENE_SLIDE_SHOT:
        ego_chr_play_motion(target, 222);
        g_camera_task.state = IXION_CAMERA_SLIDE;
        work->stateFrames = 0;
        work->state++;
        break;
    case IXION_SCENE_STOP_PARTICLES:
        if (work->stateFrames >= 2) {
            ego_part_set_active(targetPart, 0);
            ego_part_set_active(trailPart, 0);
            work->state++;
        }
        break;
    case IXION_SCENE_SLIDE_SHOT_WAITS:
        if (work->stateFrames >= 89) {
            g_camera_task.state = IXION_CAMERA_RISE;
            work->state = IXION_SCENE_RISE_SHOT;
        }
        break;
    case IXION_SCENE_RISE_SHOT:
        g_camera_task.state = IXION_CAMERA_RISE;
        work->stateFrames = 0;
        work->state++;
        break;
    case IXION_SCENE_RESUME_PARTICLES:
        if (work->stateFrames >= 1) {
            position.x = 0.0f;  /* retail does not set y */
            position.z = -50.0f;
            position.w = 1.0f;
            sceVu0ApplyMatrix(&position, targetMat->mA0, &position);
            position.y -= 50.0f;
            ego_chr_set_gravity(target, 0);
            ego_chr_set_pos(target, &position);
            ego_part_set_active(targetPart, 1);
            ego_part_set_active(trailPart, 1);
            MsEffectSetMotion(g_caster_id, 177);
            work->state++;
        }
        break;
    case IXION_SCENE_SPRITE_BURST:
        if (work->stateFrames >= 12) {
            SceneTranslation *start = &g_offset_positions[0];

            ego_anc_bld_init_directional(&g_sprite_burst, &g_effect_root, 0, 0, 0, &start->node.v, &targetMat->mA0[2]);
            g_sprite_burst.anims[0] = op_oef2_a_get(g_effect_oef2, OEF2_TABLE_DATA, 0);
            g_sprite_burst.anims[1] = op_oef2_a_get(g_effect_oef2, OEF2_TABLE_DATA, 0);
            flash->current.r = flash->current.g = flash->current.b = 180.0f;
            flash->current.a = 128.0f;
            flash->target.r = flash->target.g = flash->target.b = 0.0f;
            flash->target.a = 128.0f;
            ego_flash_start_fade_and_detach(flash, 1.0f / 30.0f, 1);
            ego_se_init(&g_scene_ses[3], &g_scene_root, &g_root_mat, &start->node, g_effect_oef2, 3);
            ego_se_start(&g_scene_ses[3], 0);
            work->state++;
        }
        break;
    case IXION_SCENE_START_RISE:
        if (work->stateFrames >= 12) {
            work->speedZ = 2.0f;
            work->speedY = -0.5f;
            work->stateFrames = 0;
            work->state = IXION_SCENE_RISE;
        }
        break;
    case IXION_SCENE_RISE: {
        EgoVec *casterPosition = &g_scene_vecs[9];

        casterPosition->v.y += work->speedY;
        casterPosition->v.z -= work->speedZ;
        if (work->stateFrames >= 30) {
            work->state = IXION_SCENE_ARRIVAL;
            goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    }
    case IXION_SCENE_PLACE_APPROACH:
        ego_chr_get_ground_pos(target, &groundPosition->v);
        g_camera_task.state = IXION_CAMERA_STOP;
        groundPosition->v.y -= 60.0f;
        groundPosition->v.z += 160.0f;
        casterAngles->v.x = 0;
        work->stateFrames = 0;
        work->state++;
        break;
    case IXION_SCENE_APPROACH:
        groundPosition->v.z -= 6.0f;
        if (MsEffectCheckMotion(g_target_ids) != 0) {
            work->state = IXION_SCENE_ARRIVAL;
        }
        break;
    case IXION_SCENE_ARRIVAL:
        TkSetVibrateStream(7, 1, op_oef2_a_get(g_effect_oef2, OEF2_TABLE_VIBRATIONS, 0));
        g_camera_task.state = IXION_CAMERA_ARRIVAL;
        work->state++;
        break;
    case IXION_SCENE_PLACE_ARRIVAL: {
        EgoVec *casterPosition;

        end_part(targetPart);
        end_part(casterPart);
        end_part(&g_scene_parts[4]);
        position.x = 0.0f;
        position.y = 0.0f;
        position.z = 30.0f;
        position.w = 1.0f;
        sceVu0ApplyMatrix(&position, targetMat->mA0, &position);
        ego_chr_set_pos(target, &position);
        Ch_MotionSetHokan((Chr *)target->chr, 0);
        casterPosition = &g_scene_vecs[9];
        casterPosition->v.x = -10.0f;
        casterPosition->v.y = 0.0f;
        casterPosition->v.z = -60.0f;
        casterPosition->v.w = 1.0f;
        casterAngles->v.x = 0;
        MsEffectSetMotion(g_caster_id, 179);
        Ch_MotionSetHokan((Chr *)caster->chr, 0);
        work->stateFrames = 0;
        work->state++;
        break;
    }
    case IXION_SCENE_BONE_PARTICLES:
        if (work->stateFrames >= 32) {
            EgoVec *scale = &g_scene_vecs[8];

            ego_vec_init(scale, &g_scene_root);
            scale->v.x = scale->v.y = scale->v.z = 1.0f;
            scale->v.w = 0.05f;
            for (i = 0; i < 2; i++) {
                EgoVec *spark = &g_scene_vecs[12 + i];
                EgoStdMat *mat = &g_scene_mats[8 + i];
                EgoNdPart *part = &g_scene_parts[5 + i];

                ego_vec_init(spark, &g_scene_root);
                ego_chr_get_bone_pos(caster, g_caster_part_bones[i], &spark->v);
                spark->v.w = 1.0f;
                ego_std_mat_init(mat, &g_scene_root, &g_root_mat, spark, &g_root_rot, scale);
                mat->order = 1;
                ego_part_init(part, &g_effect_root, mat, g_particle_cfg, &g_particle_heap_mgr, 5);
            }
            work->stateFrames = 0;
            work->state++;
        }
        break;
    case IXION_SCENE_PLAY_SOUND_5:
        if (work->stateFrames >= 53) {
            EgoStdMat *mat = &g_scene_mats[0];

            ego_se_init(&g_scene_ses[5], &g_scene_root, mat, &g_root_pos, g_effect_oef2, 5);
            ego_se_start(&g_scene_ses[5], 0);
            work->state++;
        }
        break;
    case IXION_SCENE_LAST_PARTICLE:
        if (work->stateFrames >= 60) {
            EgoNdPart *part = &g_scene_parts[0];
            EgoStdMat *mat = &g_scene_mats[0];
            EgoVec *scale = &g_scene_vecs[1];

            mat->n0 = &focus->node;
            focus->translation[1] = 2.5f;
            scale->v.x = 1.0f;
            scale->v.y = 1.0f;
            scale->v.z = 1.0f;
            scale->v.w = 0.35f * 0.35f;
            ego_part_init(part, &g_effect_root, mat, g_particle_cfg, &g_particle_heap_mgr, 8);
            ego_se_init(&g_scene_ses[4], &g_scene_root, mat, &g_root_pos, g_effect_oef2, 4);
            ego_se_start(&g_scene_ses[4], 0);
            work->state++;
        }
        break;
    case IXION_SCENE_BRIGHTEN:
        if (work->stateFrames >= 100) {
            set_scene_light(1.0f);
            ego_bg_val_start_fade_with_threshold(&g_bg_light, 0, 0.05f, 1.0f);
            work->state++;
        }
        break;
    case IXION_SCENE_WAIT_END:
        if (work->stateFrames >= 125) {
            work->state = IXION_SCENE_END;
            goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case IXION_SCENE_END:
        work->state = IXION_SCENE_END_CAMERA;
        work->stateFrames = 0;
        /* fallthrough */
    case IXION_SCENE_END_CAMERA:
        g_camera_task.state = IXION_CAMERA_END;
        work->state++;
        break;
    case IXION_SCENE_FREE:
        end_part(&g_scene_parts[0]);
        ego_chr_draw_detach(chrDraw);
        ego_chr_draw_free(chrDraw);
        ego_blur_detach(&g_target_blur);
        ego_blur_free(&g_target_blur);
        ego_chr_get_btl_pos(target, &position);
        ego_chr_set_pos(target, &position);
        ego_chr_detach(target);
        ego_chr_restore(target);
        ego_chr_get_btl_pos(caster, &position);
        ego_chr_set_pos(caster, &position);
        caster->i6C = 0;
        ego_chr_detach(caster);
        ego_chr_restore(caster);
        ego_task_unlink(call->task);
        break;
    }

    work->stateFrames++;
    work->totalFrames++;
}
