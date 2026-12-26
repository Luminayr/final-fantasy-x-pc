#include "p8_types.h"
#include "p8_api.h"

void wakizashi_track_sword_bone(P8PObj *glint)
{
    float offset[4];

    offset[0] = -30.0f;
    offset[1] = 0.0f;
    offset[2] = 0.0f;
    offset[3] = 1.0f;
    effect_target_get_bone_pos(-1, 0xE2, offset, glint->trans.f);
}
