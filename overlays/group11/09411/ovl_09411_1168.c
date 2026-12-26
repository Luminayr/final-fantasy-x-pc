/* Effect 09411 (event scene with Klikk): at frame 2 of the motion of the actor dust and small stones fall from its
 * attach points 5 and 7, at frame 8 from 4 and 8. */
#include "common.h"
#include "p8_api.h"

struct Chr;
extern int Ch_MotionGetFrame(struct Chr *chr);
extern void klikk_appear_emit_dust(float *);

void klikk_appear_footstep_check(void)
{
    float pos[4];
    int frame = Ch_MotionGetFrame(effect_target_get_handle(-1)) >> 8;

    frame -= 2;
    if (frame < 0) {
        frame = 10;
    }

    switch (frame) {
    case 0:
        effect_target_get_opt_pos(-1, 5, pos);
        klikk_appear_emit_dust(pos);
        effect_target_get_opt_pos(-1, 7, pos);
        klikk_appear_emit_dust(pos);
        break;
    case 6:
        effect_target_get_opt_pos(-1, 4, pos);
        klikk_appear_emit_dust(pos);
        effect_target_get_opt_pos(-1, 8, pos);
        klikk_appear_emit_dust(pos);
        break;
    }
}
