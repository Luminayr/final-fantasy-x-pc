#ifndef FFX_SLICE_DICE_PHASE_H
#define FFX_SLICE_DICE_PHASE_H

/* Values of `phase` in Slice & Dice (09435) and its version under water (09492). With way points that are fixed for
 * the scene (`preset`) there is one dash before the others. */
enum SliceDicePhase {
    SLICE_DICE_START_DASH = 0,
    SLICE_DICE_DASH = 1,
    SLICE_DICE_GLIDE = 2,               /* past the target, or on from the preset dash */
    SLICE_DICE_START_PRESET_DASH = 3,
    SLICE_DICE_PRESET_DASH = 4
};

#endif
