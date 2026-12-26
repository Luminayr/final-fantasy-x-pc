#ifndef FFX_EGO_BG_VAL_L_H
#define FFX_EGO_BG_VAL_L_H

#include "ego_init.h"

/* Light of the battle map with a background color, a larger version of EgoBgVal (ModelLight). */
typedef struct EgoBgValL {
    EgoNode node;
    u8 pad1C[4];
    EgoFloat4 scale;            /* 0x20 of the colors of the map */
    EgoFloat4 targetScale;      /* 0x30 */
    EgoFloat4 scaleDelta;       /* 0x40 */
    EgoFloat4 fogScale;         /* 0x50 */
    EgoFloat4 targetFogScale;   /* 0x60 */
    EgoFloat4 fogScaleDelta;    /* 0x70 */
    EgoFloat4 fog;              /* 0x80 original color */
    EgoFloat4 color;            /* 0x90 of the background */
    EgoFloat4 colorDelta;       /* 0xA0 */
    EgoFloat4 originalColor;    /* 0xB0 */
    EgoInt4 mapColor;           /* 0xC0 */
    float rate, progress;       /* 0xD0 */
    float endThreshold;         /* 0xD8 */
    float darkThreshold;        /* 0xDC */
    float colorProgress, colorRate; /* 0xE0 */
    u32 flags;                  /* 0xE8 */
    u8 padEC[4];
} EgoBgValL;

typedef struct {
    EgoBgValL *light;
    int mode;
    float rate;
} BgScaleFade;

typedef struct {
    BgScaleFade fade;
    float endThreshold;
} BgScaleFadeEnd;

typedef struct {
    EgoBgValL *light;
    EgoFloat4 *color;
    float rate;
    int restore;
} BgColorFade;

extern void EgoBgValL_init(void *);
extern void EgoBgValL_start_fade(BgScaleFade *);
extern void EgoBgValL_start_fade_with_threshold(BgScaleFadeEnd *);
extern void EgoBgValL_start_color_fade(BgColorFade *);

static __inline__ void ego_bg_val_l_init(EgoBgValL *light, EgoNode *parent)
{
    struct { EgoBgValL *light; EgoNode *parent; } args;
    args.light = light;
    args.parent = parent;
    EgoBgValL_init(&args);
}

static __inline__ void ego_bg_val_l_start_fade(EgoBgValL *light, int mode, float rate)
{
    BgScaleFade args;
    args.light = light;
    args.mode = mode;
    args.rate = rate;
    EgoBgValL_start_fade(&args);
}

static __inline__ void ego_bg_val_l_start_fade_with_threshold(EgoBgValL *light, int mode, float rate,
                                                              float endThreshold)
{
    BgScaleFadeEnd args;
    args.fade.light = light;
    args.fade.mode = mode;
    args.fade.rate = rate;
    args.endThreshold = endThreshold;
    EgoBgValL_start_fade_with_threshold(&args);
}

/* Fades the background to `color`, or with `restore` to the original color. */
static __inline__ void ego_bg_val_l_start_color_fade(EgoBgValL *light, EgoFloat4 *color, float rate, int restore)
{
    BgColorFade args;
    args.light = light;
    args.color = color;
    args.rate = rate;
    args.restore = restore;
    EgoBgValL_start_color_fade(&args);
}

#endif
