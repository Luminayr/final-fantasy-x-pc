/* Start, script, particles and end of a scene that only starts particle objects from a table (09682, 09733). The
 * includer defines the names SPAWN_SCENE_* and the type SPAWN_SCENE_WORK. */
#include "effect_script.h"
#include "p8_particle_setup.h"
#include "particle_spawn.h"
#include "p8_api.h"

extern u8 g_work_mem[];
extern u8 g_effect_oef2_data[];
extern u8 g_particle_prop_ops[];
extern EffectScriptWord g_scene_script_code[];
extern EffectScript g_scene_script;
extern int g_effect_id;
extern void *g_particle_heap_buf;
extern void *g_ppp_packet_buf;
extern SPAWN_SCENE_WORK *g_scene_work;
extern P8PppMgr g_particle_mgr;

extern void SPAWN_SCENE_CLEANUP(void);
extern void MsEffectTerminate(int);
void SPAWN_SCENE_SCRIPT_TASK(P8Task *task);
void SPAWN_SCENE_PARTICLES_TASK(P8Task *);
void SPAWN_SCENE_WORK_INIT(void);

int SPAWN_SCENE_INIT(void)
{
    u8 *mem = g_work_mem;
    P8PppMgr *mgr = &g_particle_mgr;
    P8Task *task;

    g_ppp_packet_buf = mem + 0x40000;
    g_particle_heap_buf = mem;
    g_scene_work = (SPAWN_SCENE_WORK *)(mem + 0x140000);
    mgr->cfg = P8ParticleConfig(g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, 0x40000);
    SPAWN_SCENE_WORK_INIT();
    effect_script_start(&g_scene_script, g_scene_script_code);
    task = effect_task_alloc(SPAWN_SCENE_SCRIPT_TASK);
    task->group = 1;
    effect_task_enqueue(task);
    task = effect_task_alloc(SPAWN_SCENE_PARTICLES_TASK);
    task->group = 2;
    effect_task_enqueue(task);
    return 0;
}

void SPAWN_SCENE_SCRIPT_TASK(P8Task *task)
{
    SPAWN_SCENE_WORK *work = g_scene_work;

    if (effect_script_run(&g_scene_script) == 1) {
        work->done = 1;
        SPAWN_SCENE_CLEANUP();
        effect_task_free(task);
    }
}

void SPAWN_SCENE_PARTICLES_TASK(P8Task *task)
{
    SPAWN_SCENE_WORK *work = g_scene_work;

    if (particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf) == 1 && work->done == 1) {
        MsEffectTerminate(g_effect_id);
    }
}

void SPAWN_SCENE_WORK_INIT(void)
{
    g_scene_work->done = 0;
}
