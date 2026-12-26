/* Effect 09492 (Slice & Dice, underwater): init and the two tasks of the scene. The caster dashes past the targets
 * and hits one of them on each pass; the order of the hits is random, their number per target is fixed before.
 * ovl_09492_23e8.c is the state machine of the dashes, ovl_09492_1610.c finds the way past the target. In three
 * battle scenes and against one model fixed way points replace it. 09435 is the version above water. */
#include "ffx/types.h"
#include "scene.h"

#define SLICE_DICE_SCENE g_scene
#define SLICE_DICE_MOTION_SEQ g_motion_seq
#define SLICE_DICE_INIT_STATE slice_dice_uw_init_state
#include "shared/slice_dice_scene_start.inc.c"
