#include "common.h"

#include "vector_ops.h"
#include "scene.h"

void blitz_ace_ball_trail_track(P8PObj *particle)
{
    copy_vec(&particle->trans, &g_scene_work->ballPosition);
}
