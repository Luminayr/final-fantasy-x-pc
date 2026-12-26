#include "p8_motion.h"
#include "effect_script.h"
#include "common.h"
#include "vu0.h"
#include "scene.h"
#include "scene_scripts.h"
#include "p8_api.h"
#include "ovl_resident.h"

static inline void copy_vec(void *dst, void *src)
{
    MMI_COPY_VEC_A3(dst, src);
}

extern int g_effect_id;
extern struct P8PppMgr g_particle_mgr;
extern u8 *g_ppp_packet_buf;
extern P8Motion g_caster_motion_seq;

extern void diamond_dust_scene_cleanup(void);

void diamond_dust_script_task(P8Task *task)
{
    DiamondDustWork *work = g_scene_work;
    int finished;

    finished = run_scene_scripts();
    if (finished == 0) {
        copy_vec(&work->casterMatrix.r[3], &work->casterPosition);
        effect_motion_seq_update(&g_caster_motion_seq);
        effect_camera_update_all();
    } else {
        work->finished = 1;
        diamond_dust_scene_cleanup();
        effect_task_free(task);
    }
}

void diamond_dust_particle_task(P8Task *task)
{
    DiamondDustWork *work = g_scene_work;

    if (particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf) == 1 && work->finished == 1) {
        MsEffectTerminate(g_effect_id);
    }
}
