/* The same in 19 overlays (units.json lists them), here for 09526 (Jecht Beam): the visit of a point that is given in
 * the space of a matrix. */
#include "p6_short_visit.h"
#include "scene_translation.h"
#include "ovl_resident.h"

extern void EgoVec_visit(EgoShortVisit *);

/* Built without optimization: `register` keeps the parameter out of the stack, so it stands in the original. */
void EgoRtPos2_visit(register EgoShortVisit *visit)
{
    SceneTranslation *translation;
    EgoShortVisit source;

    EgoVec_visit(visit);
    if (!(visit->done & 1)) {
        return;
    }
    translation = (SceneTranslation *)visit->cur;
    source.cur = (EgoNode *)translation->source;
    source.mark = visit->mark;
    source.cur->klass->methods[EGO_NODE_VISIT].visitShort(&source);
    sceVu0ApplyMatrix(&translation->node.v, translation->source->matrix, translation->translation);
}
