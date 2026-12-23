#ifndef FFX_OVERLAY_TARGET_SPREAD_H
#define FFX_OVERLAY_TARGET_SPREAD_H

extern float rcefTargetGetAngle(int);
extern float rcAngleDiff(float, float);

/* Expand the angular extent of the effect to include the next target. */
static inline float targetSpread(int index, float baseAngle, float spread)
{

    float angle = rcAngleDiff(rcefTargetGetAngle(index), baseAngle);

    if (spread < angle) {
        spread = angle;
    }
    return spread;
}

#endif
