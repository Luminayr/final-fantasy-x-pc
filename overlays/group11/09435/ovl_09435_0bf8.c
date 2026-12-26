/* Effect 09435 (Slice & Dice): start of the scene and its two tasks. The effect script calls slice_dice_combo_update
 * every frame until all strikes are done: the caster runs to a target, strikes with particles and damage, slides on
 * past it and turns to the next. The order of the targets is drawn at random from their numbers of hits; some battle
 * maps and enemies have fixed ways for the run. The underwater version is 09492. */
#include "ffx/types.h"
#include "motion.h"

#define SLICE_DICE_SCENE g_scene_work
#define SLICE_DICE_MOTION_SEQ g_caster_motion_seq
#define SLICE_DICE_INIT_STATE slice_dice_init_state
#include "shared/slice_dice_scene_start.inc.c"
