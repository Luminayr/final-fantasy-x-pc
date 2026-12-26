/* Effect 09524: init, main task and flash of a scene without a battle command. After 35 frames its effect script
 * starts five flashes, 30 frames apart: each is a particle at the caster together with a short light. At the end two
 * lights flash once at double strength (ovl_09524_0ba0.c). Then the original lights are restored. No damage is
 * applied. The light manager in ovl_09524_6990.c and ovl_09524_6b38.c is also used by Giga-Graviton (09517). */
#include "ffx/types.h"
#include "effect_script.h"
#include "p8_particle_setup.h"
#include "light_mgr.h"
#include "p8_api.h"

/* The members of P8PObj that this effect sets, with plain vectors: with the unions of P8PObj
 * (P8Vec) the compiler keeps the order of the stores, unlike retail. */
typedef struct SparkParticle {
    u8 pad00[0xC0];
    float rotation[4];          /* 0xC0 */
    float position[4];          /* 0xD0 */
    float offset[4];            /* 0xE0 */
    u8 padF0[0x40];
} SparkParticle;

/* EffectScript up to its first register, as a plain number: with the union EffectScriptWord the
 * compiler keeps the order of the stores in baaj_spark_flash_cb, unlike retail. */
typedef struct {
    u8 pad00[0x2C];
    int sparkIndex;             /* 0x2C */
} SparkScript;

static __inline__ void set_light_col(LightMgr *mgr, int idx, float r, float g, float b)
{
    LightSlot *light = &mgr->col[idx];
    light->cur[0] = r;
    light->cur[1] = g;
    light->cur[2] = b;
}

extern int g_targets[2];
extern int g_effect_id;
extern u8 g_work_mem[];
extern void *g_particle_heap_buf;
extern void *g_ppp_packet_buf;
extern P8PppMgr g_particle_mgr;
extern struct Oef2Hdr g_effect_oef2_data;
extern PppPropOps g_particle_prop_ops[];
extern EffectScript g_scene_script;
extern EffectScriptWord g_scene_script_code[];
extern LightMgr g_light_mgr;
extern SparkParticle g_spark_particles[];

void baaj_spark_main_task(P8Task *task);

int baaj_spark_scene_init(void)
{
    u8 *p = g_work_mem;
    P8PppMgr *mgr;

    g_particle_heap_buf = p;
    g_ppp_packet_buf = p + 0x40000;
    g_targets[0] = 0;
    g_targets[1] = 0;
    effect_targets_init_field(g_effect_id);
    mgr = &g_particle_mgr;
    mgr->cfg = P8ParticleConfig(&g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, 0x40000);
    effect_script_start(&g_scene_script, g_scene_script_code);
    effect_light_mgr_init(&g_light_mgr);
    effect_task_enqueue(effect_task_alloc(baaj_spark_main_task));
    return 0;
}

void baaj_spark_main_task(P8Task *task)
{
    int scriptDone = effect_script_run(&g_scene_script);
    int particlesDone = particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf);

    if (particlesDone == 1 && scriptDone == 1) {
        P8Task *sub;
        effect_light_mgr_restore(&g_light_mgr);
        sub = task->top;
        task->arg.value = 3;
        sub->fn = effect_task_terminate_after_delay;
    }
}

void baaj_spark_flash_cb(SparkScript *script)
{
    float pitch_yaw[4];
    float color[4];
    SparkParticle *obj = &g_spark_particles[script->sparkIndex];
    /* DEBT(FAKE): keeps the zero in a register; with 0.0f in its places 16 instructions
     * off, in a chain a = b = 0.0f 21 */
    float zero = 0.0f;

    particle_mgr_start(&g_particle_mgr, (P8PObj *)obj, 0, 0.025f, 0, 0, 0);
    effect_target_get_pos(-1, obj->position, 0);
    obj->position[1] -= 6.0f;
    obj->offset[2] = -4.0f;
    obj->rotation[1] = effect_target_get_yaw(-1);
    script->sparkIndex++;

    pitch_yaw[0] = 1.3962631f;
    pitch_yaw[1] = zero;
    effect_light_mgr_set_dir(&g_light_mgr, 2, pitch_yaw, 1);

    set_light_col(&g_light_mgr, 2, 0.8f, 0.7f, 0.7f);
    color[0] = zero;
    color[1] = zero;
    color[2] = zero;
    effect_light_mgr_set_color(&g_light_mgr, 2, color, 5);
}
