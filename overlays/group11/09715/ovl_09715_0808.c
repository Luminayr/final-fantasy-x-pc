/* Effect 09715: Covers the screen with plain white and draws one particle object in front of the camera on top of it.
 * The init here starts an effect script that shows both, waits for the end request and then ends the effect. The
 * request comes from the effect's end hook, screen_overlay_request_end (entry 0x20 of the overlay), which
 * MsEffectForceFree calls only for this effect number (0x29F) instead of freeing the overlay. 09757 (0x2C9) has the
 * same code, but MsEffectForceFree frees it like any other effect. */
#include "effect_script.h"
#include "p8_particle_setup.h"
#include "p8_api.h"

extern u8 g_work_mem[];
extern u8 g_effect_oef2_data[];
extern u8 g_particle_prop_ops[];
extern EffectScriptWord g_scene_script_code[];
extern EffectScript g_scene_script;
extern int g_effect_id;
extern int g_white_flash_draw_hook_id;
extern int g_end_requested;
extern void *g_particle_heap_buf;
extern void *g_ppp_packet_buf;
extern P8PppMgr g_particle_mgr;

extern void MsEffectTerminate(int);
void screen_overlay_script_task(P8Task *);

int screen_overlay_effect_init(void)
{
    u8 *mem = g_work_mem;
    P8PppMgr *mgr = &g_particle_mgr;
    P8Task *task;

    g_ppp_packet_buf = mem + 0x40000;
    g_particle_heap_buf = mem;
    mgr->cfg = P8ParticleConfig(g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, 0x40000);
    g_white_flash_draw_hook_id = -1;
    g_end_requested = 0;
    effect_script_start(&g_scene_script, g_scene_script_code);
    task = effect_task_alloc(screen_overlay_script_task);
    task->group = 2;
    effect_task_enqueue(task);
    return 0;
}

void screen_overlay_script_task(P8Task *task)
{
    if (effect_script_run(&g_scene_script) == 1) {
        MsEffectTerminate(g_effect_id);
    }
}

int screen_overlay_request_end(void)
{
    g_end_requested = 1;
    return 0;
}
