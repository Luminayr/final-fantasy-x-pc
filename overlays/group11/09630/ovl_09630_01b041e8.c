#include "three_pass_mesh_state.h"

extern MeshEffect09630 *g_scene_work;

void dark_shiva_summon_descent_y_reset(void)
{
    MeshEffect09630 *scene = g_scene_work;
    float y = scene->restorePosition.v.y;
    scene->poses[0].position.v.y = y;
    scene->poses[1].position.v.y = y;
}
