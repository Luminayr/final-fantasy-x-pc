/* Effect 09716: Scene on the caster alone: it plays a motion while a transparent moving texture covers its model and
 * particles appear at random places near and above its position. Then a white flash follows and the colors of the
 * model shift over 80 frames. The init here copies the mesh and colors of the caster and starts the effect script and
 * the particle task. At the end the original palettes are put back. */
#include "p8_particle_setup.h"
#include "effect_script.h"
#include "externs.h"
#include "p8_api.h"

extern u8 g_work_mem[];
extern u8 g_particle_prop_ops[];
extern EffectScriptWord g_scene_script_code[];
extern int g_targets[];
extern void *g_particle_heap_buf;
extern u8 *g_ppp_packet_buf;
extern EffectScript g_scene_script;
extern u8 *g_caster_mdc;
extern u8 *g_caster_hsv_palette;
extern u8 g_effect_oef2_data[];

extern void boss_hsv_death_work_init(void);
extern void boss_hsv_death_build_mdc(void);
extern void boss_hsv_death_init_hsv(void);
extern void boss_hsv_death_script_task(P8Task *);
extern void boss_hsv_death_particles_task(P8Task *);

int boss_hsv_death_scene_init(void)
{
    u8 *mem = g_work_mem;
    int *targets = g_targets;
    P8PppMgr *mgr;
    P8Task *task;

    g_particle_heap_buf = 0;
    g_ppp_packet_buf = mem + 0x40000;
    g_caster_mdc = mem + 0x180000;
    g_caster_hsv_palette = mem + 0x1C0000;
    g_scene_work = (BossHsvDeathWork *)(mem + 0x1C6800);
    targets[0] = 0x14;
    targets[1] = 0;
    effect_targets_init_field(g_effect_id);

    mgr = &g_particle_mgr;
    mgr->cfg = P8ParticleConfig(g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, mem, 0x40000);
    boss_hsv_death_work_init();
    boss_hsv_death_build_mdc();
    boss_hsv_death_init_hsv();
    particle_obj_pool_init(mem + 0x1C4000, 0x20);
    effect_script_start(&g_scene_script, g_scene_script_code);
    effect_set_map_color_mod(1);

    task = effect_task_alloc(boss_hsv_death_script_task);
    task->group = 1;
    effect_task_enqueue(task);

    task = effect_task_alloc(boss_hsv_death_particles_task);
    task->group = 2;
    effect_task_enqueue(task);

    return 0;
}
