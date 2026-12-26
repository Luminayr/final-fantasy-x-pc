/* Effect 09558 (Passado): chooses how the copy over a character (EgoChrOvr) is textured: mode 0 needs no TEX0, modes
 * 1 and 2 bring one. What the difference between 1 and 2 looks like is not known. */
#include "model_node.h"

typedef struct {
    CharacterDraw *obj;
    int mode;
    u32 *tex0;
} ModeMessage;

void EgoChrOvr_set_mode(ModeMessage *message)
{
    CharacterDraw *draw = message->obj;
    int mode = message->mode;

    draw->flags &= ~2;
    switch (mode) {
    case 0:
        draw->flags |= 2;
        break;
    case 2:
        draw->flags |= 2;
    case 1:
        draw->tex0[0] = message->tex0[0];
        draw->tex0[1] = message->tex0[1];
        break;
    }
    draw->mode = message->mode;
}
