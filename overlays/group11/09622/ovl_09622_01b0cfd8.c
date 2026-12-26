/* Effect 09622 (Power Wave): two functions of the copy that is drawn over a character (EgoChrOvr): one chooses its
 * texture mode and TEX0, the other gives it a palette. */
#include "ego_chr_ovr.h"

typedef struct {
    EgoChrOvr *overlay;
    int mode;
    u32 *tex0;                  /* two words, not used with CHR_OVR_TEX_CHARACTER */
} ChrOvrTexMode;

typedef struct {
    EgoChrOvr *overlay;
    Oef2Clut *clut;
} ChrOvrBlendParams;

void EgoChrOvr_set_tex_mode(ChrOvrTexMode *arg)
{
    EgoChrOvr *overlay = arg->overlay;
    int mode = arg->mode;

    overlay->flags &= ~CHR_OVR_LOAD_TEXTURE;
    switch (mode) {
    case CHR_OVR_TEX_CHARACTER:
        overlay->flags |= CHR_OVR_LOAD_TEXTURE;
        break;
    case CHR_OVR_TEX_BOTH:
        overlay->flags |= CHR_OVR_LOAD_TEXTURE;
        /* fallthrough */
    case CHR_OVR_TEX_GIVEN:
        overlay->tex0[0] = arg->tex0[0];
        overlay->tex0[1] = arg->tex0[1];
        break;
    }
    overlay->texMode = arg->mode;
}

void EgoChrOvr_set_blend_params(ChrOvrBlendParams *arg)
{
    Oef2Clut *clut = arg->clut;
    EgoChrOvr *overlay = arg->overlay;

    overlay->clutAddress = clut->address;
    overlay->clutData = clut->data;
    overlay->clutSize16 = clut->size16;
    overlay->clutFormat = clut->format;
}
