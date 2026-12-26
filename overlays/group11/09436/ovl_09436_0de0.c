/* The whole path is planned before the scene starts: its camera script reads the numbers of frames from the camera buffers. */
#include "common.h"

#include "ovl_resident.h"
#include "scene.h"
extern s32 g_low_backflip_scenes[];

extern void energy_rain_find_closest_target(void);
extern void energy_rain_plan_approach(void);
extern void energy_rain_plan_vault(void);
extern void energy_rain_plan_backflip(void);

void energy_rain_precompute_cam_buf(void) {
    u8 *base = g_work_mem;
    EnergyRainWork *work;
    s32 battle_scene;
    s32 *listed;
    s32 found;
    s32 index;

    work = (EnergyRainWork *)(base + 0x1C0000);
    g_scene_work = work;
    effect_target_get_pos(-1, &work->origin, 0);
    battle_scene = MsGetBattleScene();
    found = -1;
    listed = g_low_backflip_scenes;
    index = 0;
    while (*listed != -1) {
        if (*listed == battle_scene) {
            found = index;
            break;
        }
        listed++;
        index++;
    }
    work->lowBackflipScene = found;
    energy_rain_find_closest_target();
    energy_rain_plan_approach();
    energy_rain_plan_vault();
    energy_rain_plan_backflip();
    MsEffectSetCameraBuf(0, effect_target_get_chr_id(work->target));
    MsEffectSetCameraBuf(1, work->approachFrames);
    MsEffectSetCameraBuf(2, work->vaultFrames);
    MsEffectSetCameraBuf(3, work->backflipFrames);
}
