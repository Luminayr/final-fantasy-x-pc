/* Effect 09441 (Tornado): the start values. The center of the whirlwind is the center of all enemies, or the first
 * target in the battle scenes that are listed for it, at the height of the caster, who will turn to it. */
#include "scene.h"
#include "ovl_resident.h"
#include "p8_api.h"

extern s32 g_center_on_first_target_scenes[];

extern void effect_get_enemies_center_pos(void *);

void tornado_init_state(void) {
    float angles[4];
    SceneWork_09441 *work = g_scene;
    s32 battle_scene;
    s32 *listed;
    s32 found;
    s32 index;

    effect_target_get_pos(-1, work->origin, 0);
    work->initialYaw = effect_target_get_yaw(-1);
    battle_scene = MsGetBattleScene();
    found = -1;
    listed = g_center_on_first_target_scenes;
    index = 0;
    while (*listed != -1) {
        if (*listed == battle_scene) {
            found = index;
            break;
        }
        listed++;
        index++;
    }
    if (found < 0) {
        effect_get_enemies_center_pos(work->center);
    } else {
        effect_target_get_pos(0, work->center, 4);
    }
    work->center[1] = work->origin[1];
    vec3_dir_to_pitch_yaw(angles, work->origin, work->center);
    work->targetYaw = angles[1];
    work->turnFrames = 0x10;
    work->characterKey = -1;
    work->ready = 0;
    g_caster_motion_seq.done = 1;
    effect_overdrive_slot_reset();
}
