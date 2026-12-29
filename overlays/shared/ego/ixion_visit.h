#ifndef FFX_09114_IXION_VISIT_H
#define FFX_09114_IXION_VISIT_H

#include "shared/ego/node/short_visit.h"

/* The scene sends the same short visit to a character, a matrix or the
 * camera. Only the common prefix of an EgoIter is present. Use the typed
 * EgoShortVisit when dispatching through the node's method table. */
typedef struct {
    void *node;
    u8 done;
    u8 mark;
} IxionVisit;


#endif
