/* Starts the scene of Dragon Fang and Tornado: divides the work memory, sets up the particles and the state, and
 * starts the camera script and the two tasks of the scene. Used by 09439 and 09441; the includer declares SceneWork,
 * P8PppMgr and P8Task and defines SCENE, the scene, INIT_STATE, the function that sets the state, and SCRIPT_TASK and
 * PARTICLE_TASK, the tasks of the script and of the particles. */
#include "ffx/oef2.h"

/* Places in the work memory; the particle heap is at its start and ends where the packets begin. */
enum {
    WORK_PPP_PACKETS = 0x40000,
    WORK_FRAMEBUFFER = 0x140000,
    WORK_SCENE = 0x1A8000
};

int effect_script_work_scene_init(void)
{
    u8 *buf = g_work_mem;
    P8PppMgr *mgr = &g_particle_mgr;
    P8Task *t;

    g_ppp_packet_buf = buf + WORK_PPP_PACKETS;
    g_framebuffer_save_buf = buf + WORK_FRAMEBUFFER;
    SCENE = (SceneWork *)(buf + WORK_SCENE);
    g_particle_heap_buf = buf;
    mgr->cfg = op_oef2_a_get(&g_effect_oef2_data, OEF2_TABLE_PARTICLES, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, WORK_PPP_PACKETS);
    INIT_STATE();
    effect_script_start(&g_scene_script, g_scene_script_code);
    effect_set_map_color_mod(1);
    t = effect_task_alloc(SCRIPT_TASK);
    t->group = 1;
    effect_task_enqueue(t);
    t = effect_task_alloc(PARTICLE_TASK);
    t->group = 2;
    effect_task_enqueue(t);
    return 0;
}
