#include "model_node.h"

typedef struct {
    CharacterDraw *draw;
    int frames;
    int rampWidth;
} RampMessage;

void EgoChrOvr_start_ramp(RampMessage *message)
{
    CharacterDraw *draw = message->draw;
    float step = 1.0f;

    draw->progress = step;
    step /= message->frames;
    draw->rampWidth = message->rampWidth;
    draw->flags |= 8;
    draw->step = step;
}
