#include "p8_effects.h"
#include "ovl_resident.h"


extern void effect_se_play(void *, int, int, int);
extern void effect_se_3d_play(void *, int, P8SoundSequence *, int);
extern int effect_se_3d_move(void *, int, P8SoundSequence *, int);
extern int effect_list_push_back(P8List *, P8SeqCmd *);
extern int effect_list_remove(P8List *, P8SeqCmd *);
extern void effect_list_iter_next(P8List *);
extern P8SeqCmd *effect_list_iter_get(P8List *);

s32 effect_sound_seq_update_gated(P8SoundSequence *sequence) {
    P8List *list;
    P8SeqCmd *node;
    s32 loop;
    u16 flags;
    s32 done;

    if (Sg_GetCurExecFrames() == 0) {
        return 0;
    }
    if (sequence->wait > 0) {
        sequence->wait--;
    }

    list = &sequence->list;
    list->links.iter.cur = list->links.iter.head;
    while ((node = effect_list_iter_get(list)) != 0) {
        /* moving sounds follow the sequence until they are over */
        if (effect_se_3d_move(sequence->resource, node->arg1, sequence, node->arg3) == 1) {
            effect_list_remove(list, node);
        }
        if (node == effect_list_iter_get(list)) {
            effect_list_iter_next(list);
        }
    }

    if (sequence->wait == 0) {
        loop = 1;
        do {
            node = &sequence->commands[sequence->pc++];
            switch (node->type) {
            case P8_SEQ_PLAY:
                effect_se_play(sequence->resource, node->arg1, node->arg2, node->arg3);
                break;
            case P8_SEQ_PLAY_3D_MOVING:
                effect_list_push_back(list, node);
            case P8_SEQ_PLAY_3D:
                effect_se_3d_play(sequence->resource, node->arg1, sequence, node->arg3);
                break;
            case P8_SEQ_WAIT:
                sequence->wait = node->arg1;
                loop = 0;
                break;
            case P8_SEQ_END:
                sequence->pc--;
                sequence->flags |= 0x8000;
                loop = 0;
                break;
            case P8_SEQ_NOTHING:
                break;
            }
        } while (loop != 0);
    }

    /* 0x8000: the commands are at their end; 0x4000: the moving sounds are over, too */
    flags = sequence->flags;
    done = flags >> 15;
    if (done == 1 && list->count == 0) {
        sequence->flags = flags | 0x4000;
    }
    return done;
}
