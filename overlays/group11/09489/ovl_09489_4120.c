#define CLEAR_COLOR EgoNode_detach
#include "color_transition_update.h"

void EgoFlash_visit(EgoIter *iter)
{
    UpdateColorTransition(iter);
}

void EgoFlash_start_fade(ColorTransitionMessage *args)
{
    ColorTransition *transition = args->transition;
    sceVu0SubVector(&transition->delta, &transition->target, &transition->current);
    transition->step = args->step;
    transition->remaining = args->repetitions;
    transition->phase = 0.0f;
}
