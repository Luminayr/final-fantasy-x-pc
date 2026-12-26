/* Effect 09558 (Passado): constructor of the copy of a character (EgoChrOvr), here the glowing copy that is drawn
 * instead of the caster. It starts white and without a model; the model is built later. The normals of the character are calculated
 * from now on. */
#include "model_node.h"
#include "ovl_resident.h"

extern EgoClass g_ego_chr_ovr_class; /* EgoChrOvr */

void EgoChrOvr_init(CharacterInit *arg)
{
    CharacterDraw *draw = arg->draw;

    EgoAttachNode(&draw->node, arg->parent, &g_ego_chr_ovr_class);
    sceVu0UnitMatrix(draw->matrix);
    draw->source = arg->source;
    draw->texture = arg->texture;
    draw->flags = 2;
    draw->transform = arg->transform;
    draw->light = arg->light;
    draw->model = 0;
    draw->color = 0x80808080;
    draw->baseLevel = 0x80;
    draw->lightLevel = 0;
    draw->fogBlendHeight = 0.0f;
    draw->delay = 1;
    draw->fogEdgeY = 20000.0f;
    draw->mode = 0;
    ego_chr_set_draw_en_effect(draw->source, 0);
    Ch_SetCalcNorm((Chr *)draw->source->chr, 1);
}
