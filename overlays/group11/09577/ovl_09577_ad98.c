/* Effect 09577 (Anima is summoned): a node that remembers the last positions of another one. */
#include "p6_overlay.h"
#include "p6_short_visit.h"
#include "p6_consume.h"

void EgoRing_reserve_full_wrap(EgoReservation *);

void EgoVecStk_consume(EgoConsume *arg)
{
    ConsumeRingSegments(arg);
}

void EgoVecStk_free(void)
{
}

void EgoVecStk_visit(EgoShortVisit *visit)
{
    EgoVisitShortChildren(visit);
    if (visit->done & 1) {
        EgoSourceRing *stack = (EgoSourceRing *)visit->cur;
        EgoReservation reservation;
        EgoShortVisit sourceVisit;
        EgoNode *source;

        source = stack->source;
        sourceVisit.mark = visit->mark;
        sourceVisit.cur = source;
        EgoVisitShortNode(source, &sourceVisit);
        reservation.ring = &stack->ring;
        reservation.count = 1;
        EgoRing_reserve_full_wrap(&reservation);
        sceVu0CopyVector(reservation.segments[0], &((EgoVec *)stack->source)->v);
    }
}
