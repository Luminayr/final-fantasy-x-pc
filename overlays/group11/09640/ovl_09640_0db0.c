/* Effect 09640: a scene between the caster and the first target; no battle command uses it. It places the hidden
 * caster where the first target stands. Then the caster is shown and both play a motion in a burst of particles, with
 * blur, a shake and a darkened picture. After 83 frames the target disappears and the caster stays. The scene deals
 * no damage. */
#include "ffx/types.h"
#include "p8_motion.h"
#include "effect_script.h"
#include "effect_camera.h"
#include "ffx/oef2.h"
#include "rock_swirl.h"
#include "vu0.h"

#include "ovl_resident.h"
#include "scene_scripts.h"
#include "p8_api.h"
static inline void copy_vec(void *dst, void *src)
{
    MMI_COPY_VEC_A3(dst, src);
}

extern PppPropOps g_particle_prop_ops[];
extern EffectScriptWord g_scene_script_code[];
extern EffectScriptWord g_camera_script_code[];
extern int g_effect_id;
extern P8PppMgr g_particle_mgr;
extern u8 *g_particle_heap_buf;
extern u8 *g_ppp_packet_buf;
extern P8Motion g_target_motion_seq;
extern s32 g_target_motion_seq_done;
extern P8Motion g_caster_motion_seq;
extern s32 g_caster_motion_seq_done;
extern Oef2Hdr g_effect_oef2_data;
extern u8 g_work_mem[];

extern void effect_camera_free_thunk(P8Task *);

void rock_swirl_script_task(P8Task *task);
void rock_swirl_particles_task(P8Task *);
void rock_swirl_setup_anchors(void);
void rock_swirl_camera_init(void);

/* Places in the work memory. */
enum {
    WORK_HEAP_SIZE = 0x20000,
    WORK_PARTICLES = 0x60000,
    WORK_PPP_PACKETS = WORK_PARTICLES + WORK_HEAP_SIZE,
    WORK_SHAPE_PACKETS = 0x160000,
    WORK_ANIMATED_PARTICLES = 0x1A0000,
    WORK_SCENE = 0x1C0000
};

int rock_swirl_scene_init(void)
{
    u8 *heap = g_work_mem;
    P8PppMgr *mgr = &g_particle_mgr;
    P8Task *task;

    g_ppp_packet_buf = heap + WORK_PPP_PACKETS;
    g_particle_heap_buf = 0;
    g_shape_packet_buf = heap + WORK_SHAPE_PACKETS;
    g_scene_work = (RockSwirlScene *)(heap + WORK_SCENE);
    mgr->cfg = op_oef2_a_get(&g_effect_oef2_data, OEF2_TABLE_PARTICLES, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, heap + WORK_PARTICLES, WORK_HEAP_SIZE);
    rock_swirl_setup_anchors();
    rock_swirl_camera_init();
    effect_script_start(&g_scene_script, g_scene_script_code);
    effect_script_start(&g_camera_script, g_camera_script_code);
    effect_set_map_color_mod(1);
    task = effect_task_alloc(rock_swirl_script_task);
    task->group = 1;
    effect_task_enqueue(task);
    animated_particle_pool_init(heap + WORK_ANIMATED_PARTICLES, 1024);
    task = effect_task_alloc(rock_swirl_particles_task);
    task->group = 2;
    effect_task_enqueue(task);
    return 0;
}

void rock_swirl_script_task(P8Task *task)
{
    RockSwirlScene *work = g_scene_work;
    int finished;

    finished = run_scene_scripts();
    if (finished == 0) {
        copy_vec(&work->casterMatrix[3], &work->casterPosition);
        effect_motion_seq_update(&g_target_motion_seq);
        effect_motion_seq_update(&g_caster_motion_seq);
        effect_camera_update_all();
    } else {
        work->scriptDone = 1;
        effect_camera_free_thunk(task);
        effect_task_free(task);
    }
}

void rock_swirl_particles_task(P8Task *task)
{
    RockSwirlScene *work = g_scene_work;

    if (particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf) == 1 && work->scriptDone == 1) {
        MsEffectTerminate(g_effect_id);
    }
}

void rock_swirl_setup_anchors(void)
{
    EffectVec position, rotation, offset;
    RockSwirlScene *work = g_scene_work;

    effect_target_get_pos(0, &position, 0);
    copy_vec(&work->targetStart, &position);
    rotation.x = 0.0f;
    rotation.y = effect_target_get_yaw(0);
    rotation.z = 0.0f;
    copy_vec(&work->targetRotation, &rotation);
    copy_vec(&work->targetPosition, &position);
    effect_target_set_org_mtx(0, work->targetMatrix);
    effect_target_make_scale_rot_mtx(0, work->targetMatrix, &rotation);
    copy_vec(&work->targetMatrix[3], &work->targetPosition);
    copy_vec(&work->casterRotation, &rotation);
    copy_vec(&work->casterPosition, &position);
    work->casterPosition.y += 47.0f;
    effect_target_set_org_mtx(-1, work->casterMatrix);
    effect_target_make_scale_rot_mtx(-1, work->casterMatrix, &rotation);
    copy_vec(&work->casterMatrix[3], &work->casterPosition);
    effect_target_set_visible_appear(-1, 1);
    effect_target_set_visible(-1, 0);
    work->targetYaw = rotation.y;
    copy_vec(&work->targetOffsetPosition, &work->targetPosition);
    offset.x = 0.0f;
    offset.y = 0.0f;
    offset.z = -5.0f;
    vec3_add_rotated_offset(&rotation, &work->targetOffsetPosition, &offset);
    work->scriptDone = 0;
    g_target_motion_seq_done = 1;
    g_caster_motion_seq_done = 1;
}

void rock_swirl_camera_init(void)
{
    RockSwirlScene *work = g_scene_work;
    EffectCamera *camera;

    effect_camera_init(0);
    camera = effect_camera_get_slot(0);
    camera->useTransform = 1;
    sceVu0UnitMatrix(camera);
    sceVu0RotMatrixY(camera, camera, work->targetYaw);
    copy_vec(&camera->transform.m[3], &work->targetPosition);
}
