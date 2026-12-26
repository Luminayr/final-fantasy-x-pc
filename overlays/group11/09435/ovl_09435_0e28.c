/* Overlay 09435: Slice & Dice, state at the start: place of the caster, fixed way points if the battle scene or the
 * model of the target has them, and the radius of the arena. */
#include "motion.h"
#include "ovl_resident.h"
#include "p8_api.h"

extern int g_dash_waypoint_scenes[];
extern int g_small_arena_scenes[];
extern int g_dash_waypoint_target_models[];

extern void slice_dice_set_target_weights(int);

void slice_dice_init_state(void)
{
    float center[4];
    TargetScene *scene = g_scene_work;
    TargetMotion_09435 *motion = &scene->motion;
    int sceneId;
    int index;
    float radius;

    effect_target_get_pos(-1, scene->origin, 0);
    scene->yaw = effect_target_get_yaw(-1);
    sceneId = MsGetBattleScene();
    index = -1;
    {
        int *entry = g_dash_waypoint_scenes;
        int i = 0;

        for (; *entry != -1; entry++, i++) {
            if (*entry == sceneId) {
                index = i;
                break;
            }
        }
    }
    motion->preset = index;
    radius = 100.0f;
    /* No points for this scene: perhaps the target has some. The arena has a radius of 100, in some scenes of 50. */
    if (index == -1 && sceneId != 0x02050000) {
        int *list;
        int model;

        for (list = g_small_arena_scenes; *list != -1; list++) {
            if (*list == sceneId) {
                radius = 50.0f;
                break;
            }
        }
        model = effect_target_get_model_id(0);
        index = -1;
        {
            int i = 0;
            int *entry = g_dash_waypoint_target_models;

            for (; *entry != -1; entry++, i++) {
                if (*entry == model) {
                    index = i;
                    break;
                }
            }
        }
        if (index != -1) {
            motion->alternate = index;
            motion->preset = -2;
        }
        motion->limitRadius = 1;
    } else {
        motion->limitRadius = 0;
    }

    motion->radius = radius;
    effect_get_map_center(center);
    /* a caster who stands outside already is not kept inside */
    if (vec3_distance_xz(center, scene->origin) > motion->radius) {
        motion->limitRadius = 0;
    }
    motion->alternateSide = 0;
    slice_dice_set_target_weights(-1);
    scene->afterimage = -1;
    scene->done = 0;
    g_caster_motion_seq.done = 1;
}
