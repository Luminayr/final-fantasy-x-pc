#include "model_node.h"

s32 EgoChrOvr_cleanup_norm(CharacterDraw **arg)
{
    struct Chr *character = (Chr *)(*arg)->source->chr;

    Ch_TextureSetImageBase(character, -1, -1);
    Ch_TextureSetClutBase(character, -1, -1);
    return Ch_SetCalcNorm(character, 0);
}
