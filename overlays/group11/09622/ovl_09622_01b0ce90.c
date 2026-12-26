/* Effect 09622 (Power Wave): three functions of the copy that is drawn over a character (EgoChrOvr): one marks it as
 * done, one sets the height at which it fades out and how that height moves, one builds its model with the texture of
 * the effect. */
#include "ego_chr_ovr.h"
#include "ffx/model_work.h"
#include "ovl_resident.h"

typedef struct {
    EgoChrOvr *overlay;
    float fogBlendHeight, fogEdgeY, fogEdgeYGoal, fogEdgeYStep;
} ChrOvrFadeRange;

/* Arguments of EgoChrOvr_build_mdc, see ego_chr_ovr_build_mdc. */
typedef struct {
    EgoChrOvr *overlay;
    void *buffer;
    int size;                   /* of the buffer, then of the model in it */
    int imageBase, clutBase;    /* in video memory, in words of 32 bits; not read here */
    int mode;                   /* 0x14 */
    void *work;                 /* 0x18 */
    int hidden;                 /* 0x1C */
} ChrOvrBuild;

void EgoChrOvr_mark_done(EgoChrOvr **arg)
{
    (*arg)->flags |= 0x10;
}

void EgoChrOvr_set_fade_range(ChrOvrFadeRange *arg)
{
    EgoChrOvr *overlay = arg->overlay;

    overlay->fogBlendHeight = arg->fogBlendHeight;
    overlay->flags |= 4;
    overlay->fogEdgeY = arg->fogEdgeY;
    overlay->fogEdgeYGoal = arg->fogEdgeYGoal;
    overlay->fogEdgeYStep = arg->fogEdgeYStep;
}

/* One half of the GS register TEX0; the base of the texels is in the first one, the base of the CLUT in the second. */
static __inline__ u32 tex0_word(Oef2Texture *texture, int index)
{
    return ((u32 *)&texture->header)[index];
}

/* Builds the model with the base addresses of the overlay's texture; nothing happens when the buffer is too small. */
int EgoChrOvr_build_mdc(ChrOvrBuild *arg)
{
    EgoChrOvr *overlay = arg->overlay;
    struct Chr *chr = (Chr *)overlay->source->chr;
    int size = op_mdc_size_get(chr, arg->mode, 0);

    if (arg->size < size) {
        NO_RESULT;
    }
    arg->size = size;
    overlay->model = arg->buffer;
    Ch_TextureSetImageBase(chr, -1, tex0_word(overlay->texture, 0) & 0x3FFF);
    Ch_TextureSetClutBase(chr, -1, (tex0_word(overlay->texture, 1) >> 5) & 0x3FFF);
    if (arg->hidden) {
        op_mdc_all_make_delhide(arg->buffer, chr, arg->mode, arg->work);
    } else {
        op_mdc_all_make(arg->buffer, chr, arg->mode, arg->work);
    }
    Ch_TextureSetImageBase(chr, -1, -1);
    return Ch_TextureSetClutBase(chr, -1, -1);
}
