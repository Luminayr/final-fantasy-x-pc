/* Effect 09609 (the reels of Wakka): sets up a group of three reels with the strips that belong to the command. It
 * starts at the right edge of the screen, from where it moves in over 15 frames. */
#include "reels_slot.h"

extern ReelStrip g_reel_strips[3][3];
extern ReelStrip g_aurochs_reel_strips[3];

void reels_slot_group_init(ReelsSlot *slot) {
    s32 index = slot->cur_idx;
    ReelGroup *group = &slot->groups[index];
    Reel *reel;
    ReelStrip *strip;
    s32 speed;
    s32 i;

    switch (slot->reel_sets[index]) {
    case 0:
    default:
        strip = g_reel_strips[0];
        speed = 0x3000;
        break;
    case 1:
        strip = g_reel_strips[1];
        speed = 0x3000;
        break;
    case 2:
        strip = g_reel_strips[2];
        speed = 0x3000;
        break;
    case 3:
        strip = g_aurochs_reel_strips;
        speed = 0x3000;
        break;
    }

    reel = group->reels;
    for (i = 0; i < 3; i++, reel++) {
        reel->strip = strip;
        reel->pos = 0;
        reel->target = 0;
        reel->pulse_phase = 0;
        reel->state = REEL_STOPPED;
        strip++;
    }

    group->spin_speed = speed;
    group->reels_x = 0x200;
    group->reels_y = 0xA2;
    group->timer = 15;
    group->cur_reel = 0;
    group->state = REEL_GROUP_MOVES_IN;
    group->visible = 1;
}
