#include "p8_motion.h"
#include "trail_scene.h"

extern P8Motion g_caster_motion_seq;
extern s32 g_caster_motion_seq_done;

void reels_scene_state_reset(void) {
    TrailScene *scene = g_scene;

    effect_target_get_pos(-1, scene->origin.f, 0);
    scene->yaw = effect_target_get_yaw(-1);
    scene->sequenceState = 0;
    scene->sequenceIndex = 0;
    scene->sequenceDone = 0;
    g_caster_motion_seq_done = 1;
}

void reels_scene_cleanup(void) {
    effect_motion_seq_end(&g_caster_motion_seq, 0);
    effect_caster_weapon_show();
}
