#ifndef FFX_COLOR_TRANSITION_H
#define FFX_COLOR_TRANSITION_H

#include "p6_node.h"

typedef struct {
    float r, g, b, a;
} EffectColor;

/* A colored flash (EgoFlash). The start computes delta = target - current. Every frame delta * step is added to
 * current, the color is packed into one word and drawn over the screen. At the target it begins again from the first
 * color, `remaining` times in all; with bit 0 of `flags` the node then leaves its parent. */
typedef struct {
    EgoNode node;
    u8 pad1C[4];
    EffectColor current;
    EffectColor target;
    EffectColor delta;
    float phase;
    float step;
    s32 remaining;
    u16 flags;
    u8 drawMode;
    u8 pad5F;
} ColorTransition;

typedef struct {
    ColorTransition *transition;
    struct EgoNode *parent;
} ColorTransitionInit;

typedef struct {
    ColorTransition *transition;
    float step;
    s32 repetitions;
} ColorTransitionMessage;

static inline void initWhiteFade(ColorTransition *color)
{
    color->current.b = 255.0f;
    color->target.a = 128.0f;
    color->current.g = 255.0f;
    color->current.r = 255.0f;
    color->current.a = 0.0f;
    color->target.b = 255.0f;
    color->target.g = 255.0f;
    color->target.r = 255.0f;
}

static inline void initWhiteFadeOut(ColorTransition *color)
{
    color->current.b = 255.0f;
    color->current.a = 128.0f;
    color->current.g = 255.0f;
    color->current.r = 255.0f;
    color->target.b = 255.0f;
    color->target.g = 255.0f;
    color->target.r = 255.0f;
    color->target.a = 0.0f;
}

#endif
