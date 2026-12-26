/* Effect 09646: a summoning scene for three characters, the caster and the two with the character ids just above it.
 * Two effect scripts drive it, one for the characters, one for camera and sound. One after the other the three are
 * shown, each first as a prop model (0x301A to 0x301C), then as the real character, with a flash, zoom blur and
 * particles. Then they stand by the first target and glide to their end places. The scene deals no damage. */
#include "ffx/types.h"
#include "p8_motion.h"
#include "effect_script.h"
#include "effect_camera.h"
#include "../../magus_summon_work.h"
#include "p8_particle_setup.h"
#include "vu0.h"

#include "ovl_resident.h"
#include "externs.h"
#include "scene_scripts.h"

#define MAGUS_SISTERS 1
#include "magus_scene.h"
#include "p8_api.h"

#include "vector_ops.h"
extern u8 g_work_mem[];
extern PppPropOps g_particle_prop_ops[];
extern float g_sister_glide_frames[];
extern EffectScriptWord g_scene_script_code[];
extern EffectScriptWord g_camera_script_code[];
extern EffectTargetTable g_targets;
extern P8PppMgr g_particle_mgr;
extern s32 g_particle_heap_buf;
extern u8 *g_ppp_packet_buf;
extern P8Motion g_summoner_motion_seq;
extern s32 g_summoner_motion_seq_done;
extern P8Motion g_left_sister_motion_seq;
extern s32 g_left_sister_motion_seq_done;
extern P8Motion g_center_sister_motion_seq;
extern s32 g_center_sister_motion_seq_done;
extern P8Motion g_right_sister_motion_seq;
extern s32 g_right_sister_motion_seq_done;
extern MagusSummonWork *g_scene_work;

void magus_summon_script_task(P8Task *task);
void magus_summon_particles_task(P8Task *);
void magus_summon_work_init(void);
void magus_summon_camera_init(void);
void magus_summon_cleanup(void);

void magus_summon_load_sisters(void)
{
    effect_chr_load_start(MAGUS_LEFT_MODEL);
    effect_chr_load_start(MAGUS_CENTER_MODEL);
    effect_chr_load_start(MAGUS_RIGHT_MODEL);
}

s32 magus_summon_poll_sisters_loaded(void)
{
    s32 left = effect_chr_load_poll(MAGUS_LEFT_MODEL);
    if (left != 1) {
        return 0;
    }
    {
        s32 loaded = effect_chr_load_poll(MAGUS_CENTER_MODEL);
        if (loaded != 1) {
            return 0;
        }
        if (effect_chr_load_poll(MAGUS_RIGHT_MODEL) != 1) {
            loaded = 0;
        }
        return loaded;
    }
}

/* Places in the work memory; the particle heap is at its start. */
enum {
    WORK_HEAP_SIZE = 0x40000,
    WORK_PPP_PACKETS = WORK_HEAP_SIZE,
    WORK_SHAPE_PACKETS = 0x140000,
    WORK_ANIMATED_PARTICLES = 0x180000,
    WORK_SCENE = 0x1A0000
};

s32 magus_summon_scene_init(void)
{
    u8 *base;
    EffectTargetTable *targets;
    s32 id;
    P8PppMgr *mgr;
    P8Task *task;

    op_oef2_set2(&g_sound_oef2_data);
    base = g_work_mem;
    g_particle_heap_buf = 0;
    g_ppp_packet_buf = base + WORK_PPP_PACKETS;
    g_shape_packet_buf = base + WORK_SHAPE_PACKETS;
    g_scene_work = (MagusSummonWork *)(base + WORK_SCENE);

    targets = &g_targets;
    id = effect_target_get_chr_id(-1);
    targets->ids[1] = ++id;
    targets->handles[id] = (uptr)MsGetChrHandle(id);
    targets->ids[2] = ++id;
    targets->handles[id] = (uptr)MsGetChrHandle(id);
    targets->count = 3;

    mgr = &g_particle_mgr;
    mgr->cfg = P8ParticleConfig(&g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, base, WORK_HEAP_SIZE);
    magus_summon_work_init();
    magus_summon_camera_init();
    effect_script_start(&g_scene_script, g_scene_script_code);
    effect_script_start(&g_camera_script, g_camera_script_code);
    effect_set_map_color_mod(1);

    task = effect_task_alloc(magus_summon_script_task);
    task->group = 1;
    effect_task_enqueue(task);

    animated_particle_pool_init(base + WORK_ANIMATED_PARTICLES, 0x400);

    task = effect_task_alloc(magus_summon_particles_task);
    task->group = 2;
    effect_task_enqueue(task);
    return 0;
}

void magus_summon_script_task(P8Task *task)
{
    MagusSummonWork *work = g_scene_work;
    s32 finished;

    finished = run_scene_scripts();
    if (finished == 0) {
        copy_vec(work->chrMatrices[0].r[3].f, work->poses[0].position.f);
        copy_vec(work->chrMatrices[1].r[3].f, work->poses[1].position.f);
        copy_vec(work->chrMatrices[2].r[3].f, work->poses[2].position.f);
        copy_vec(work->chrMatrices[3].r[3].f, work->poses[3].position.f);
        copy_vec(work->chrMatrices[4].r[3].f, work->poses[4].position.f);
        copy_vec(work->chrMatrices[5].r[3].f, work->poses[5].position.f);
        copy_vec(work->chrMatrices[6].r[3].f, work->poses[6].position.f);
        effect_motion_seq_update(&g_summoner_motion_seq);
        effect_motion_seq_update(&g_left_sister_motion_seq);
        effect_motion_seq_update(&g_center_sister_motion_seq);
        effect_motion_seq_update(&g_right_sister_motion_seq);
        effect_camera_update_all();
    } else {
        work->finished = 1;
        magus_summon_cleanup();
        effect_task_free(task);
    }
}

void magus_summon_particles_task(P8Task *task)
{
    MagusSummonWork *work = g_scene_work;
    if (particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf) == 1 && work->finished == 1) {
        MsEffectTerminate(g_effect_id);
    }
}

void magus_summon_work_init(void)
{
    float casterPos[4];
    float casterAngles[4];
    MagusSummonWork *work;
    float *angles;

    work = g_scene_work;
    effect_target_get_pos(0, casterPos, 0);
    copy_vec(work->origin.f, casterPos);
    casterAngles[0] = 0.0f;
    casterAngles[1] = effect_target_get_yaw(0);
    {
        float *dst = work->poses[0].rotation.f;
        casterAngles[2] = 0.0f;
        casterAngles[3] = 0.0f;
        angles = casterAngles;
        copy_vec(dst, angles);
    }
    copy_vec(work->poses[0].position.f, casterPos);
    effect_target_set_org_mtx(0, &work->chrMatrices[0]);
    effect_target_make_scale_rot_mtx(0, &work->chrMatrices[0], angles);
    copy_vec(work->chrMatrices[0].r[3].f, work->poses[0].position.f);

    copy_vec(work->poses[1].rotation.f, angles);
    copy_vec(work->poses[1].position.f, casterPos);
    effect_target_set_org_mtx(-1, &work->chrMatrices[1]);
    effect_target_make_scale_rot_mtx(-1, &work->chrMatrices[1], angles);
    copy_vec(work->chrMatrices[1].r[3].f, work->poses[1].position.f);

    copy_vec(work->poses[2].rotation.f, angles);
    copy_vec(work->poses[2].position.f, casterPos);
    effect_target_set_org_mtx(1, &work->chrMatrices[2]);
    effect_target_make_scale_rot_mtx(1, &work->chrMatrices[2], angles);
    copy_vec(work->chrMatrices[2].r[3].f, work->poses[2].position.f);

    copy_vec(work->poses[3].rotation.f, angles);
    copy_vec(work->poses[3].position.f, casterPos);
    effect_target_set_org_mtx(2, &work->chrMatrices[3]);
    effect_target_make_scale_rot_mtx(2, &work->chrMatrices[3], angles);
    copy_vec(work->chrMatrices[3].r[3].f, work->poses[3].position.f);

    effect_target_set_visible_appear(-1, 1);
    effect_target_set_visible_appear(1, 1);
    effect_target_set_visible_appear(2, 1);
    effect_target_set_visible(-1, 0);
    effect_target_set_visible(1, 0);
    effect_target_set_visible(2, 0);

    work->finished = 0;
    work->yaw = casterAngles[1];
    g_summoner_motion_seq_done = 1;
    g_left_sister_motion_seq_done = 1;
    g_center_sister_motion_seq_done = 1;
    g_right_sister_motion_seq_done = 1;
}

void magus_summon_camera_init(void)
{
    MagusSummonWork *work = g_scene_work;
    EffectCamera *camera;

    effect_camera_init(0);
    camera = effect_camera_get_slot(0);
    camera->useTransform = 1;
    sceVu0UnitMatrix(camera);
    sceVu0RotMatrixY(camera, camera, work->yaw);
    copy_vec(camera->transform.m[3], work->poses[0].position.f);
}

void magus_summon_cleanup(void)
{
    Ch_Dispose(effect_target_get_handle(MAGUS_LEFT_TARGET));
    Ch_Dispose(effect_target_get_handle(MAGUS_CENTER_TARGET));
    Ch_Dispose(effect_target_get_handle(MAGUS_RIGHT_TARGET));
    effect_chr_dispose_with_mgrp(MAGUS_LEFT_MODEL);
    effect_chr_dispose_with_mgrp(MAGUS_CENTER_MODEL);
    effect_chr_dispose_with_mgrp(MAGUS_RIGHT_MODEL);
    effect_set_map_render(1);
    effect_camera_free();
}

void magus_summon_spawn_sisters_ready(void)
{
    float rot[4];
    float offset[4];
    MagusSummonWork *work = g_scene_work;
    EffectTargetTable *targets = &g_targets;
    void *chr;

    chr = effect_chr_alloc_with_mgrp(MAGUS_LEFT_MODEL);
    targets->handles[MAGUS_LEFT_CHR] = (uptr)chr;
    targets->ids[MAGUS_LEFT_TARGET] = MAGUS_LEFT_CHR;
    Ch_EnClip(chr, 0);

    chr = effect_chr_alloc_with_mgrp(MAGUS_CENTER_MODEL);
    targets->handles[MAGUS_CENTER_CHR] = (uptr)chr;
    targets->ids[MAGUS_CENTER_TARGET] = MAGUS_CENTER_CHR;
    Ch_EnClip(chr, 0);

    chr = effect_chr_alloc_with_mgrp(MAGUS_RIGHT_MODEL);
    targets->handles[MAGUS_RIGHT_CHR] = (uptr)chr;
    targets->ids[MAGUS_RIGHT_TARGET] = MAGUS_RIGHT_CHR;
    Ch_EnClip(chr, 0);

    targets->count += 3;

    rot[0] = 0.0f;
    rot[1] = work->yaw;
    rot[2] = 0.0f;
    rot[3] = 0.0f;
    offset[1] = 0.0f;
    offset[3] = 1.0f;

    /* the places: two 16.5 units to the sides and 0.8 in front of the origin, the middle one 15.5 behind it */
    copy_vec(work->poses[MAGUS_SISTERS].position.f, work->origin.f);
    offset[0] = -16.5f;
    offset[2] = -0.8f;
    vec3_add_rotated_offset(rot, work->poses[MAGUS_SISTERS].position.f, offset);

    copy_vec(work->poses[MAGUS_SISTERS + 1].position.f, work->origin.f);
    offset[0] = 0.0f;
    offset[2] = 15.5f;
    vec3_add_rotated_offset(rot, work->poses[MAGUS_SISTERS + 1].position.f, offset);

    copy_vec(work->poses[MAGUS_SISTERS + 2].position.f, work->origin.f);
    offset[0] = 16.5f;
    offset[2] = -0.8f;
    vec3_add_rotated_offset(rot, work->poses[MAGUS_SISTERS + 2].position.f, offset);

    /* the models stand there, 1 unit higher and twice as large, the left one 2.2 times */
    effect_target_set_org_mtx(MAGUS_LEFT_TARGET, &work->chrMatrices[MAGUS_MODELS]);
    copy_vec(work->poses[MAGUS_MODELS].rotation.f, work->poses[MAGUS_SISTERS].rotation.f);
    {
        float *dst = work->poses[MAGUS_MODELS].position.f;
        copy_vec(dst, work->poses[MAGUS_SISTERS].position.f);
    }
    work->poses[MAGUS_MODELS].position.f[1] -= 1.0f;
    effect_target_make_scale_rot_mtx(MAGUS_LEFT_TARGET, &work->chrMatrices[MAGUS_MODELS], work->poses[MAGUS_MODELS].rotation.f);
    mtx_scale_xyz(&work->chrMatrices[MAGUS_MODELS], 2.2f);
    effect_target_set_org_mtx_scale(MAGUS_LEFT_TARGET, 2.2f);

    effect_target_set_org_mtx(MAGUS_CENTER_TARGET, &work->chrMatrices[MAGUS_MODELS + 1]);
    copy_vec(work->poses[MAGUS_MODELS + 1].rotation.f, work->poses[MAGUS_SISTERS + 1].rotation.f);
    {
        float *dst = work->poses[MAGUS_MODELS + 1].position.f;
        copy_vec(dst, work->poses[MAGUS_SISTERS + 1].position.f);
    }
    work->poses[MAGUS_MODELS + 1].position.f[1] -= 1.0f;
    effect_target_make_scale_rot_mtx(MAGUS_CENTER_TARGET, &work->chrMatrices[MAGUS_MODELS + 1], work->poses[MAGUS_MODELS + 1].rotation.f);
    mtx_scale_xyz(&work->chrMatrices[MAGUS_MODELS + 1], 2.0f);
    effect_target_set_org_mtx_scale(MAGUS_CENTER_TARGET, 2.0f);

    effect_target_set_org_mtx(MAGUS_RIGHT_TARGET, &work->chrMatrices[MAGUS_MODELS + 2]);
    copy_vec(work->poses[MAGUS_MODELS + 2].rotation.f, work->poses[MAGUS_SISTERS + 2].rotation.f);
    {
        float *dst = work->poses[MAGUS_MODELS + 2].position.f;
        copy_vec(dst, work->poses[MAGUS_SISTERS + 2].position.f);
    }
    work->poses[MAGUS_MODELS + 2].position.f[1] -= 1.0f;
    effect_target_make_scale_rot_mtx(MAGUS_RIGHT_TARGET, &work->chrMatrices[MAGUS_MODELS + 2], work->poses[MAGUS_MODELS + 2].rotation.f);
    mtx_scale_xyz(&work->chrMatrices[MAGUS_MODELS + 2], 2.0f);
    effect_target_set_org_mtx_scale(MAGUS_RIGHT_TARGET, 2.0f);
}

void magus_summon_short_dim_focus(void)
{
    MagusSummonWork *work = g_scene_work;
    Sg_SetFocus(0, 0x10000);
    Sg_SetFocus(1, 0x20000);
    effect_screen_fade_gray_start(&work->fades[0], 1.0f, 0.34f, 1, 0);
}

#define MAGUS_GLIDE_FRAMES g_sister_glide_frames
#include "magus_sisters.inc.c"
