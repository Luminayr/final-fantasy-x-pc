#ifndef FFX_TRACKER_UPDATE_H
#define FFX_TRACKER_UPDATE_H

#include "particle_tracker.h"
#include "p6_visit.h"

extern void SAMPLE_PARTICLE_POSITION(ParticlePositionQuery *);

static inline void UpdateParticleTracker(EgoIter *visit)
{
    EgoVisitChildren(visit);

    if (visit->done & 1) {
        ParticleTracker *tracker = (ParticleTracker *)visit->cur;
        if (tracker->particle != 0) {
            ParticlePositionQuery args;
            args.particle = tracker->particle;
            args.position = tracker->position;
            args.sampleTime = tracker->sampleTime;
            SAMPLE_PARTICLE_POSITION(&args);
            if (args.atEnd != 0) {
                tracker->flags |= 1;
            } else {
                tracker->flags &= ~1;
            }
        }
    }
}

#endif
