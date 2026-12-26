/* Effect 09468 (Sunburst, Dark Matter): sets up a node that runs one particle and draws it in a callback of its own,
 * before the second ordering table is sent. */
#include "particle_runtime.h"
#include "ovl_09468_node.h"
#include "ovl_resident.h"

extern EgoClass g_ego_wot_part_class; /* EgoWotPart */
extern void EgoWotPart_draw_cb(void *part, void *context);

void EgoWotPart_init(EgoWotPartInit *args) {
    EgoWotPart *part = args->part;
    EgoNode *parent = args->parent;
    part->node.klass = &g_ego_wot_part_class;
    part->node.mark = 0xFF;
    part->node.last = &part->node;
    part->node.first = &part->node;
    part->node.parent = parent;
    part->node.b1B = 0;
    if (parent != 0) {
        part->node.next = parent;
        part->node.prev = parent->last;
        if (parent->last == parent) { parent->first = &part->node; } else { parent->last->next = &part->node; }
        parent->last = &part->node;
        parent->count++;
    }
    part->flags = 0;
    part->delay = 0;
    {
        HeapMgr *heap = args->heap;
        PppPdt *pdt = PARTICLE_PART(args->res->config.parts, args->index);
        part->transform = args->transform;
        part->heap = heap;
        g_PppCurrentHeapMgr = heap;
        _pppStartPart(&part->particle, 0x1000, pdt, 1);
    }
    {
        EgoFloat4 *scale = &args->res->scale[args->index];
        sceVu0CopyVector(&args->part->scale, scale);
    }
    part->context = 0;
    part->partCallbacks = 0;
    part->callbackId = op_func_before_wot_set(EgoWotPart_draw_cb, part, 0, 0);
}
