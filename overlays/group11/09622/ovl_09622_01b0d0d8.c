/* Effect 09622 (Power Wave): constructor of the copy that is drawn over a character (EgoChrOvr). It starts white and
 * without a model, with its texture not moved. */
#include "ego_chr_ovr.h"
#include "ovl_resident.h"
#include "p6_attach.h"

/* Arguments of EgoChrOvr_init, see ego_chr_ovr_init. */
typedef struct {
    EgoChrOvr *overlay;
    EgoNode *parent;
    EgoChr *source;
    EgoStdMat *transform;
    Oef2Texture *texture;
} ChrOvrInit;

extern EgoClass g_ego_chr_ovr_class; /* EgoChrOvr */

void EgoChrOvr_init(ChrOvrInit *arg)
{
    EgoChrOvr *overlay = arg->overlay;

    EgoAttachNode(&overlay->node, arg->parent, &g_ego_chr_ovr_class);
    sceVu0UnitMatrix(overlay->matrix);
    overlay->texture = arg->texture;
    overlay->flags = CHR_OVR_LOAD_TEXTURE;
    overlay->source = arg->source;
    overlay->transform = arg->transform;
    overlay->delay = 1;
    overlay->color = 0x80808080;
    overlay->fogEdgeY = 20000.0f;
    overlay->model = 0;
    overlay->fogBlendHeight = 0.0f;
    overlay->offsetU = 0;
    overlay->offsetV = 0;
    overlay->texMode = CHR_OVR_TEX_CHARACTER;
}
