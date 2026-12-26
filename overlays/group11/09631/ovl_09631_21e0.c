#include "effect_script.h"
#include "scene.h"
#include "p8_api.h"
#include "ovl_resident.h"

extern int g_wing_trail_bone_ids[];

void bahamut_summon_back_color_lerp_start(int *color, int frames);
void model_trail_draw(void *trail, void *basis, void *curPos);

void bahamut_summon_set_back_color_from_script(EffectScript *script)
{
    int color[4];

    color[0] = script->reg[0].number;
    color[1] = script->reg[1].number;
    color[2] = script->reg[2].number;
    color[3] = 0x80;
    bahamut_summon_back_color_lerp_start(color, script->reg[3].number);
}

typedef DarkBahamutWork BahamutScene;
#include "bahamut_wing_trails.inc.c"
