#ifndef FFX_P6_FADE_MODEL_H
#define FFX_P6_FADE_MODEL_H

#include "common.h"
#include "ego_init.h"

/* Shared by the tasks that set up a model and fade it. */

/* Second model drawn over a character (EgoChrOvr). */
typedef struct {
    u8 pad00[0x78];
    u8 red, green, blue, alpha;
    u8 pad7C[0x1C];
    s32 offset0, offset1;
} EgoFadeDraw;

typedef struct {
    EgoTask task;
    u32 state;
    u8 pad1C[0x14];
    s32 speed0, timer, speed1;
    s32 accel0, accel1;
    EgoChr *target;
    u8 pad48[8];
    EgoFadeDraw draw;
} EgoFadeModel;

extern void EgoChr_set_shade_color_thunk(void *);
extern void EgoChrOvr_init(void *);
extern void EgoChrOvr_build_mdc(void *);
extern void EgoChrOvr_mark_done(void *);

static __inline__ void ego_chr_set_shade_color(EgoChr *chr, float red, float green, float blue, int frames)
{
    struct { EgoChr *chr; float red, green, blue; int frames; } m;
    m.chr = chr;
    m.red = red;
    m.green = green;
    m.blue = blue;
    m.frames = frames;
    EgoChr_set_shade_color_thunk(&m);
}

static __inline__ void ego_chr_ovr_init(EgoFadeDraw *draw, EgoNode *parent, EgoChr *chr, EgoStdMat *transform,
                                        void *texture)
{
    struct { EgoFadeDraw *draw; EgoNode *parent; EgoChr *chr; EgoStdMat *transform; void *texture; } m;
    m.draw = draw;
    m.parent = parent;
    m.chr = chr;
    m.transform = transform;
    m.texture = texture;
    EgoChrOvr_init(&m);
}

/* Builds the packets of the second model in `buffer`; `work` is scratch memory. The function does not read the two
 * bases. */
static __inline__ void ego_chr_ovr_build_mdc(EgoFadeDraw *draw, void *buffer, int size, int imageBase, int clutBase,
                                             int mode, void *work, int hidden)
{
    struct { EgoFadeDraw *draw; void *buffer; int size, imageBase, clutBase, mode; void *work; int hidden; } m;
    m.draw = draw;
    m.buffer = buffer;
    m.size = size;
    m.imageBase = imageBase;
    m.clutBase = clutBase;
    m.mode = mode;
    m.work = work;
    m.hidden = hidden;
    EgoChrOvr_build_mdc(&m);
}

static __inline__ void ego_chr_ovr_mark_done(EgoFadeDraw *draw)
{
    EgoFadeDraw *m = draw;
    EgoChrOvr_mark_done(&m);
}

#endif
