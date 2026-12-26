#include "three_pass_mesh_state.h"
#include "p8_api.h"

extern MeshEffect09630 *g_scene_work;

void shiva_summon_crystal_draw_stop(void)
{
    MeshEffect09630 *work = g_scene_work;
    if (work->meshTask != 0) {
        effect_task_free(work->meshTask);
        work->meshTask = 0;
    }
}
