/* Effect 09431 (Total Annihilation): sets up a node of the Ego runtime that draws a mesh with the matrix of another
 * node, in its plain color. */
#include "p6_overlay.h"
#include "p6_attach.h"

typedef struct MeshData20968 MeshData20968;

typedef struct {
    EgoNode node;
    EgoStdMat *transform;
    MeshData20968 *mesh;
    u32 color;
} Node20968;

typedef struct {
    Node20968 *node;
    EgoNode *parent;
    EgoStdMat *transform;
    MeshData20968 *mesh;
} Arg20968;

extern EgoClass g_ego_omd_class; /* EgoOmd */

void EgoOmd_init(Arg20968 *params)
{
    Node20968 *node = params->node;
    EgoLinkChild(&node->node, params->parent);
    node->transform = params->transform;
    node->mesh = params->mesh;
    node->color = 0x80808080;
    params->node->node.klass = &g_ego_omd_class;
}
