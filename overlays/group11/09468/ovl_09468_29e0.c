#include "ovl_09468_node.h"

void EgoWotPart_set_visible(EgoWotPartControl *args) {
    EgoWotPart *part = args->part;
    if (args->value != 0) { part->flags &= ~2U; } else { part->flags |= 2U; }
}
