#include "model_node.h"

void EgoChrOvr_restore_chr(CharacterDraw **arg)
{
    CharacterDraw *draw = *arg;

    ego_chr_set_draw_en_effect(draw->source, 1);
    draw->flags |= RESTORE_CHARACTER;
}

typedef struct {
    CharacterDraw *draw;
    float fogBlendHeight, fogEdgeY, fogEdgeYGoal, fogEdgeYStep;
} FogParams;

void EgoChrOvr_set_fade_params(FogParams *args)
{
    CharacterDraw *draw = args->draw;

    draw->fogBlendHeight = args->fogBlendHeight;
    draw->flags |= 4;
    draw->fogEdgeY = args->fogEdgeY;
    draw->fogEdgeYGoal = args->fogEdgeYGoal;
    draw->fogEdgeYStep = args->fogEdgeYStep;
}
