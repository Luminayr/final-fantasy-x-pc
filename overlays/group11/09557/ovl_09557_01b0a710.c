#include "camisade.h"

extern void EgoNode_attach(EgoVecGdHitInit *);

void EgoVecGdHit_init_base(register EgoVecGdHitInit *init)
{
    EgoNode_attach(init);
    init->vec->ground = 0.0f;
}
