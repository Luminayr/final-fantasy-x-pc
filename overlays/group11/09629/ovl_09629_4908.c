#include "../09622/ego_chr_ovr.h"

typedef struct {
    EgoChrOvr *overlay;
    Oef2Clut *clut;
} ChrOvrBlendParams;

void EgoChrOvr_set_blend_params(ChrOvrBlendParams *arg)
{
    Oef2Clut *clut = arg->clut;
    EgoChrOvr *overlay = arg->overlay;

    overlay->clutAddress = clut->address;
    overlay->clutData = clut->data;
    overlay->clutSize16 = clut->size16;
    overlay->clutFormat = clut->format;
}
