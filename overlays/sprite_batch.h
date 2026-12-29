#ifndef FFX_SPRITE_BATCH_H
#define FFX_SPRITE_BATCH_H

#include "sprite_animation.h"

typedef struct {
    float previous[4];
    float pos[96][4];
    float velocity[96][4]; /* W is the particle's scale. */
    u16 angle[96];
    SpriteFrameCursor frames[96];
    ShapeAnimation *animation;
    u8 padE54[0x18];
    u32 phase;
    s32 timer, count;
} SpriteBatch;

/* The same 16-byte stride indexes both arrays. Pass the batch base plus
 * this stride so the EE can use displacement loads for either vector. */
#define SPRITE_BATCH_OFFSET(field) ((__SIZE_TYPE__)&((SpriteBatch *)0)->field)
#define SPRITE_POSITION(base) ((float *)((base) + SPRITE_BATCH_OFFSET(pos)))
#define SPRITE_VELOCITY(base) ((float *)((base) + SPRITE_BATCH_OFFSET(velocity)))

static inline void draw_batch_frame(SpriteBatch *batch, int cursorOffset, SpriteDraw *draw)
{

    int offset = cursorOffset;
    ShapeAnimation *anim = batch->animation;

    u8 *base = (u8 *)((__SIZE_TYPE__)offset + (__SIZE_TYPE__)batch);
    SpriteFrameCursor *frame = (SpriteFrameCursor *)(base + SPRITE_BATCH_OFFSET(frames));
    s16 count;

    count = anim->packetCount;

    if (frame->frame < count) {
        draw_sprite_key(frame, anim, draw, 0);
    }
}

#endif
