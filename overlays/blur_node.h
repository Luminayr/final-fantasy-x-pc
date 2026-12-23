#ifndef FFX_BLUR_NODE_H
#define FFX_BLUR_NODE_H

#include "p6_overlay.h"
#include "color_and_scalar_fade.h"
#include "transform_node_init.h"

typedef EgoVec BlurPositionNode;

typedef struct {
    EgoNode node;
    u8 pad1C[4];
    ColorAndScalarChannels fade;
    BlurPositionNode *position;
    ComponentTransformNode *transform;
    u8 bufferOffset; /* Added to the current draw buffer index, modulo two. */
} BlurNode;

typedef struct {
    BlurNode *object;
    void *parent;
    BlurPositionNode *position;
    ComponentTransformNode *transform;
} BlurNodeInit;

static inline void initBlurFade(BlurNode *node)
{
    node->fade.currentColor[0] = node->fade.currentColor[1] = node->fade.currentColor[2] = 64.0f;
    node->fade.currentColor[3] = 0.0f;
    node->fade.targetColor[0] = node->fade.targetColor[1] = node->fade.targetColor[2] = 128.0f;
    node->fade.targetColor[3] = 64.0f;
    node->fade.currentScalar = 1.0f;
    node->fade.targetScalar = 0.9f;
}

/* Several scene controllers use the same fade setup with different rates.
 * Keep both the stack slot and the pointer used for channel rate stores. */
#define START_BLUR_FADE_29(slot, ptr, field, blurNode, start) \
    START_BLUR_FADE(slot, ptr, field, blurNode, start, 1.0f / 29.0f)

#define START_BLUR_FADE(slot, ptr, field, blurNode, start, fadeRate) { \
    __typeof__(ptr) fadeArg = (ptr); \
    float currentRGB = 64.0f; \
    float targetRGB = 128.0f; \
    float currentScalar = 1.0f; \
    float targetScalar; \
    float rate; \
    /* DEBT(FAKE): Keep the call pointer separate from the store base. */ \
     \
    /* DEBT(FAKE): Finish loading RGB and the initial scalar before the target. */ \
     \
    targetScalar = 0.9f; \
 \
     \
    *(volatile float *)&(blurNode)->fade.targetColor[0] = targetRGB; \
    *(volatile float *)&(blurNode)->fade.targetColor[3] = currentRGB; \
    *(volatile float *)&(blurNode)->fade.currentScalar = currentScalar; \
    *(float *)&(blurNode)->fade.targetScalar = targetScalar; \
    /* DEBT(FAKE): Delay the rate until both scalar stores complete. */ \
     \
    rate = (fadeRate); \
 \
     \
    *(void *volatile *)&(slot).field.object = (blurNode); \
    *(volatile float *)&(ptr)->field.scalarRate = rate; \
    *(volatile float *)&(blurNode)->fade.currentColor[2] = currentRGB; \
    *(volatile float *)&(blurNode)->fade.currentColor[1] = currentRGB; \
    *(volatile float *)&(blurNode)->fade.currentColor[0] = currentRGB; \
    *(volatile float *)&(blurNode)->fade.currentColor[3] = 0.0f; \
    *(volatile float *)&(blurNode)->fade.targetColor[2] = targetRGB; \
    *(volatile float *)&(blurNode)->fade.targetColor[1] = targetRGB; \
    *(volatile int *)&(slot).field.mode = 0; \
    (ptr)->field.colorRate = rate; \
    start(&fadeArg->field); \
}

#endif
