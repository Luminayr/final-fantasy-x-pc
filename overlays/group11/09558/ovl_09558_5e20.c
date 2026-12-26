#include "model_node.h"

void EgoChrOvr_enable(CharacterDraw **arg)
{
    CharacterDraw *draw = *arg;
    draw->flags |= 1;
}
