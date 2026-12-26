#include "common.h"

#include "vector_ops.h"
#include "ovl_resident.h"
#include "scene.h"

void blitz_ace_afterimage_start(void)
{
    BlitzAceWork *work = g_scene_work;
    work->afterimage = op_et_weapon_afterimage(effect_target_get_handle(-1), 0, 0, 0, 0, 0, 0);
}

void blitz_ace_afterimage_fade(void)
{
    BlitzAceWork *work = g_scene_work;
    op_et_weapon_afterimage_fade(work->afterimage);
    work->afterimage = -1;
}
