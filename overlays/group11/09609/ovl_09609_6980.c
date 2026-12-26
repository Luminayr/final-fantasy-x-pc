#include "p8_motion.h"
#include "common.h"
#include "ovl_resident.h"
#include "p8_api.h"

extern P8Motion g_caster_motion_seq;

void reels_scene_cleanup_unpause(void) {
    Sg_SetPause(0);
    effect_motion_seq_end(&g_caster_motion_seq, 0);
}
