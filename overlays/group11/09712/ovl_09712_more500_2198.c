/* Effect 09712 (Delta Attack, short): the buttons of a pad with repeat. */
#include "common.h"

extern u16 g_pad_held[], g_pad_rept[], g_pad_trig[];

u16 scene_pad_get_repeat(int i)
{
    return g_pad_rept[i];
}
