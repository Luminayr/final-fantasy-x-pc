#ifndef FFX_MODEL_LIGHT_FADE_H
#define FFX_MODEL_LIGHT_FADE_H

#include "common.h"

/* Light of the battle map (EgoBgVal): scales of the map colors and of the fog color. The larger version EgoBgValL has
 * the members of the fog under their right names. */
typedef struct {
    u8 pad00[0x20];
    float currentColor[4];   /* Scale of the map colors and of the back color. */
    float color[4];          /* Its target. */
    float colorDelta[4];
    float currentAmbient[4]; /* Scale of the fog color. */
    float factors[4];        /* Its target. */
    float ambientDelta[4];
    float originalAmbient[4]; /* Fog color of the map. */
    int originalColor[4];    /* Back color of the map. */
    float rate;
    float progress;
    float endThreshold;
    float darkThreshold;
    u32 flags;
} ModelLight;

typedef struct {
    ModelLight *object;
    struct EgoNode *parent;
} ModelLightInit;

typedef struct {
    ModelLight *object;
    s32 mode;
    float rate;
} LightFadeSetup;

typedef struct {
    LightFadeSetup fade;
    float endThreshold;
} LightFadeWithThreshold;

#endif
