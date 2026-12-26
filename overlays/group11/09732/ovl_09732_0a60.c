/* Effect 09732: scene at a fixed place of a map; no battle command uses it. The init starts a short effect script and
 * the particle task. The script starts one particle part at a position from a table and then, for 150 frames, one
 * flying sprite per frame from one of five bones of the acting character, picked at random (ovl_09732_0c90.c). The
 * effect ends when the script and the particle part are finished; it does not wait for the sprites. */
#include "effect_script.h"
#include "p8_particle_setup.h"
#include "particle_spawn.h"
#include "p8_api.h"
#include "ffx/types_shape.h"

extern int g_targets[2];
extern int g_effect_id;
extern P8PppMgr g_particle_mgr;
extern void *g_particle_heap_buf;
extern void *g_ppp_packet_buf;
extern EffectScript g_scene_script;
extern ParticleSpawnScene *g_scene_work;
extern void *g_shape_packet_buf;
extern ShapeDrawWork g_shape_draw_work;
extern u8 g_work_mem[];
extern u8 g_effect_oef2_data[];
extern u8 g_particle_prop_ops[];
extern EffectScriptWord g_scene_script_code[];

extern void overpass_expl1_cleanup_stub(void);
extern void MsEffectTerminate(int);
void overpass_expl1_script_task(P8Task *task);
void overpass_expl1_particles_task(P8Task *);
void overpass_expl1_work_init(void);

int overpass_expl1_scene_init(void)
{
    u8 *mem = g_work_mem;
    P8PppMgr *mgr;
    P8Task *task;

    g_particle_heap_buf = mem;
    g_ppp_packet_buf = mem + 0x40000;
    g_shape_packet_buf = mem + 0x140000;
    g_scene_work = (ParticleSpawnScene *)(mem + 0x170000);
    g_targets[0] = 20;
    g_targets[1] = 0;
    effect_targets_init_field(g_effect_id);
    mgr = &g_particle_mgr;
    mgr->cfg = P8ParticleConfig(g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, 0x40000);
    overpass_expl1_work_init();
    effect_script_start(&g_scene_script, g_scene_script_code);

    task = effect_task_alloc(overpass_expl1_script_task);
    task->group = 1;
    effect_task_enqueue(task);

    animated_particle_pool_init(mem + 0x160000, 0x200);

    task = effect_task_alloc(overpass_expl1_particles_task);
    task->group = 2;
    effect_task_enqueue(task);
    return 0;
}

void overpass_expl1_script_task(P8Task *task)
{
    ParticleSpawnScene *scene = g_scene_work;

    shape_draw_work_reset();
    g_shape_draw_work.draw.packet = g_shape_packet_buf;
    if (effect_script_run(&g_scene_script) == 1) {
        scene->done = 1;
        overpass_expl1_cleanup_stub();
        effect_task_free(task);
    }
}

void overpass_expl1_particles_task(P8Task *task)
{
    ParticleSpawnScene *scene = g_scene_work;

    if (particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf) == 1 && scene->done == 1) {
        MsEffectTerminate(g_effect_id);
    }
}

void overpass_expl1_work_init(void)
{
    g_scene_work->done = 0;
}
