/* Overlay 09490: Power Shot, runs the motions of a character after a list of commands (P8MotCmd): starts one, waits
 * until it ends or for a number of frames, then takes the next. */
#include "p8_motion.h"

#include "ovl_resident.h"
#include "p8_api.h"
extern signed char Ch_GetWaitMotion(void *);
extern void Ch_MotionSetNextHokan(void *, s32);
extern void Ch_ResetMotion(void *);
extern int Ch_SetSequence(void *, u32);
extern void Ch_SetSysMotion(void *chr, int grp, int idx);
extern s32 Ch_GetSeqFrame(void *);
extern void effect_target_cloth_reset_with_norm(int);
extern void effect_motion_seq_set_speed(P8Motion *, s32);

static __inline__ int motion_ended(void *chr)
{
    int ended = 1;

    if (Ch_GetWaitMotion(chr) != 0) {
        ended = 0;
    }
    return ended;
}

s32 effect_motion_seq_update_gated(P8Motion *seq) {
    const P8MotCmd *command;
    s32 frames;
    s32 ready;

    if (seq->done == 1) {
        return 1;
    }
    if (Sg_GetCurExecFrames() == 0) {
        return 0;
    }

    /* ready: the motion has ended, or the frames of the command are over */
    if (seq->wait == 0) {
        seq->timer++;
        /* kind 0 is a motion of the battle, 1 one of the character's own, 2 a system motion */
        if (seq->kind == 0) {
            ready = MsEffectCheckMotion(seq->slot);
        } else {
            ready = motion_ended((void *)seq->handle);
        }
    } else {
        seq->wait--;
        ready = seq->wait == 0;
    }

    if (ready) {
        while (1) {
            /* the next command; those that only set something take no time */
            seq->pc++;
            command = &seq->cmds[seq->pc];
            switch (command->cmd) {
            case P8_MOTION_SET_SPEED:
                effect_motion_seq_set_speed(seq, command->arg);
                continue;
            case P8_MOTION_NO_BLEND:
                Ch_MotionSetNextHokan((void *)seq->handle, 0);
                continue;
            case P8_MOTION_RESET_CLOTH:
                effect_target_cloth_reset_with_norm(seq->id);
                continue;
            case P8_MOTION_NONE:
                frames = 1;
                break;
            default:
                switch (seq->kind) {
                case 0:
                    frames = MsEffectSetMotion(seq->slot, command->cmd);
                    break;
                case 1:
                    Ch_ResetMotion((void *)seq->handle);
                    Ch_SetSequence((void *)seq->handle, command->cmd);
                    frames = Ch_GetSeqFrame((void *)seq->handle);
                    break;
                case 2:
                    Ch_ResetMotion((void *)seq->handle);
                    Ch_SetSysMotion((void *)seq->handle, 1, command->cmd);
                    frames = Ch_GetSeqFrame((void *)seq->handle);
                    break;
                default:
                    frames = 1;
                    break;
                }
                break;
            }
            break;
        }

        /* how long it lasts, or what comes after it */
        switch (command->arg) {
        case P8_WAIT_END_0:
            effect_motion_seq_end(seq, 0);
            break;
        case P8_WAIT_MOTION:
            seq->wait = 0;
            seq->timer = 0;
            break;
        case P8_WAIT_END_1:
            effect_motion_seq_end(seq, 1);
            break;
        case P8_WAIT_DONE:
            seq->done = 1;
            break;
        case P8_WAIT_END_3:
            effect_motion_seq_end(seq, 3);
            break;
        case P8_WAIT_END_2:
            effect_motion_seq_end(seq, 2);
            break;
        case P8_WAIT_REPEAT:
            /* a motion without a length: motion 0x10 instead, else one frame */
            if (frames <= 0) {
                s32 kind = seq->kind;
                if (kind == 0) {
                    frames = MsEffectSetMotion(seq->slot, 0x10);
                    if (frames <= kind) {
                        frames = 1;
                    }
                } else {
                    frames = 1;
                }
            }
            seq->wait = frames;
            seq->pc--;
            break;
        default:
            seq->wait = command->arg;
            break;
        }
    }

    return seq->done;
}
