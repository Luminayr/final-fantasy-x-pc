#include "model_node.h"

typedef struct {
    CharacterDraw *draw;
    Oef2Clut *clut;
} ClutParams;

void EgoChrOvr_set_color_cfg(ClutParams *args)
{
    CharacterDraw *draw = args->draw;

    draw->clutAddress = args->clut->address;
    draw->clutData = args->clut->data;
    draw->clutSize16 = args->clut->size16;
    draw->clutFormat = args->clut->format;
}
