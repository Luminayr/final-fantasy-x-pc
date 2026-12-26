#include "effect_script.h"
#include "scene.h"
#include "ovl_resident.h"
#include "p8_api.h"

extern s32 MsEffectChrMotionSync(unsigned char);

void effect_allies_motion_sync_wait(EffectScript *command) {
    s32 count;
    u8 *list;
    u8 self;
    s32 done = 1;
    s32 i;

    list = MsGetBattleList(BATTLE_LIST_PARTY, &count);
    self = effect_target_get_chr_id(-1);
    for (i = 0; i < count; i++) {
        u8 chr = list[i];
        if (chr != self && MsEffectChrMotionSync(chr) != 0) {
            done = 0;
        }
    }
    if (done == 1) {
        command->state = EFFECT_SCRIPT_RUNNING;
    }
}
