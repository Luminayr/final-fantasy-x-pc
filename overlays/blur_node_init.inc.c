/* Ties a blur node to its parent. The includer defines BLUR_NODE_INIT_FUNC, the function, BLUR_NODE_INIT_VT, the class of the
 * node, and BLUR_NODE_INIT_FLAG, the flags of its fade. */
#include "blur_node.h"
#include "p6_attach.h"

extern EgoClass BLUR_NODE_INIT_VT;

void BLUR_NODE_INIT_FUNC(BlurNodeInit *a)
{
    EgoAttachNode(&a->object->node, a->parent, &BLUR_NODE_INIT_VT);
    a->object->transform = a->transform;
    a->object->position = a->position;
    a->object->bufferOffset = 0;
    a->object->fade.flags = BLUR_NODE_INIT_FLAG;
}
