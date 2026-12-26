/* Overlay 09609: Wakka's Reels, the game with the three reels. Starts and turns them, stops one for each press of the
 * circle button (or when the time is up), finds three equal symbols and hands the symbols to the battle code. */
#include "common.h"
#include "ffx/op_timed.h"
#include "ffx/op_pad.h"

#include "externs.h"
#include "reels_slot.h"
#include "gs_packet.h"

extern s32 g_reel_stop_bounce_offsets[];
extern s32 g_effect_id;
extern ReelsSlot g_reels_slot;
extern struct Oef2Hdr g_tex_se_oef2_data;

extern void MsSetReelResult(s32, u8 *, float, float);
extern void TOBtlInitLimitTimer(void);
extern void TOBtlSetLimitTimerPos(short, short);
extern void TOBtlSetLimitTimerDuration(float);
extern void TOBtlStartLimitTimer(void);
extern void TOBtlStopLimitTimer(void);
extern void TOBtlStandbyLimitTimer(void);
extern void TOBtlClearLimitTimer(void);
extern float TOBtlGetLimitTimerNowTime(void);
extern void TOBtlStartWakkaSuccessAnm(void);
extern s32 TOBtlGetWakkaSuccessAnmStatus(void);
extern void reels_slot_group_init(ReelsSlot *);
extern u16 effect_controller_get_trig_hist(s32);

void reels_slot_commit_result(void);

void reels_slot_group_spin_start(ReelGroup *group) {
    Reel *reel = group->reels;
    s32 i;
    for (i = 0; i < 3; i++, reel++) {
        reel->speed = 0;
        reel->timer = 20;
        reel->state = REEL_STARTS;
    }
}

/* From 0, with `frames` left, to `full` at the end. */
static inline s32 speed_up(s32 full, s32 left, s32 frames)
{
    return (full * (frames - left)) / frames;
}

s32 reels_slot_group_spin_step(ReelGroup *group) {
    Reel *reel = group->reels;
    s32 i;
    s32 done = 0;
    s32 stopped = 0;

    for (i = 0; i < 3; i++, reel++) {
        switch (reel->state) {
        case REEL_STOPPED:
            done++;
            break;
        case REEL_STARTS:
            reel->timer--;
            if (reel->timer <= 0) {
                reel->speed = group->spin_speed;
                reel->state = REEL_TURNS;
            } else {
                reel->speed = speed_up(group->spin_speed, reel->timer, 20);
            }
            reel->pos -= reel->speed;
            break;
        case REEL_TURNS:
            {
                s32 stop = 0;
                if (group->cur_reel == i) {
                    s32 pressed = effect_controller_get_trig_hist(0);
                    float timeLeft = TOBtlGetLimitTimerNowTime();
                    if ((pressed & OP_PAD_CIRCLE) || timeLeft == 0.0f) {
                        effect_se_play(&g_tex_se_oef2_data, 0, 0x40, 0x100);
                        stop = 1;
                        reel->state = REEL_STOPS;
                    }
                }
                if (stop == 0) {
                    reel->pos -= reel->speed;
                    break;
                }
            }
            /* fallthrough */
        case REEL_STOPS:
            {
                /* it stops on a whole symbol, 0x10000 is one; then it bounces for 7 frames and stands in the 8th */
                s32 fraction = reel->pos & 0xFFFF;
                s32 symbolStart;
                if (reel->speed < fraction) {
                    reel->pos -= reel->speed;
                    break;
                }
                symbolStart = reel->pos - fraction;
                reel->pos = symbolStart;
                reel->target = symbolStart;
                reel->timer = 8;
                reel->state = REEL_BOUNCES;
                stopped = 1;
            }
            /* fallthrough */
        case REEL_BOUNCES:
            reel->timer--;
            if (reel->timer <= 0) {
                reel->speed = 0;
                reel->pos = reel->target;
                reel->state = REEL_STOPPED;
            } else {
                reel->pos = reel->target + g_reel_stop_bounce_offsets[reel->timer];
            }
            break;
        }
        if (reel->pos < 0) {
            reel->pos += reel->strip->count << 16;
        }
    }

    if (stopped == 1) {
        group->cur_reel++;
    }
    return done >= 3;
}

/* The symbol in the middle of the window; `pos` is the one at the top. */
s32 reels_slot_get_symbol(Reel *reel) {
    s32 index = (reel->pos >> 16) + 1;
    if (index >= reel->strip->count) {
        index = 0;
    }
    return reel->strip->symbols[index];
}

s32 reels_slot_group_check_match(ReelGroup *group) {
    Reel *reel = group->reels;
    s32 i;
    s32 first;
    s32 match = 1;

    first = reels_slot_get_symbol(reel);
    for (i = 1; i < 3; i++) {
        reel++;
        if (first != reels_slot_get_symbol(reel)) {
            match = 0;
            break;
        }
    }
    group->is_match = match;
    return match;
}

s32 reels_slot_group_step(ReelsSlot *slot) {
    ReelGroup *group = &slot->groups[slot->cur_idx];
    s32 finished = 0;

    switch (group->state) {
    case REEL_GROUP_MOVES_IN:
        group->timer--;
        if (group->timer <= 0) {
            TOBtlInitLimitTimer();
            TOBtlSetLimitTimerDuration(20.0f);
            TOBtlSetLimitTimerPos(0x138, 0x81);
            TOBtlStandbyLimitTimer();
            TOBtlStartLimitTimer();
            group->reels_x = 0xA6;
            reels_slot_group_spin_start(group);
            group->state = REEL_GROUP_TURNS;
        } else {
            /* in from the right in 15 frames */
            float blend = curve_blend_5pt(0.0f, -0.05f, -0.1f, 0.2f, 1.0f, (float)group->timer / 15.0f);
            group->reels_x = (s32)((1.0f - blend) * 166.0f + blend * 512.0f);
        }
        break;
    case REEL_GROUP_TURNS:
        if (reels_slot_group_spin_step(group) == 1) {
            TOBtlStopLimitTimer();
            group->time_left = TOBtlGetLimitTimerNowTime();
            if (reels_slot_group_check_match(group) == 1) {
                effect_se_play(&g_tex_se_oef2_data, 1, 0x40, 0x100);
                TOBtlStartWakkaSuccessAnm();
                group->timer = 1;
            } else {
                group->timer = 5;
            }
            group->state = REEL_GROUP_SHOWS_RESULT;
        }
        break;
    case REEL_GROUP_SHOWS_RESULT:
        if (group->is_match == 1) {
            if (TOBtlGetWakkaSuccessAnmStatus() == 0) {
                break;
            }
        }
        group->timer--;
        if (group->timer <= 0) {
            TOBtlClearLimitTimer();
            group->timer = 10;
            group->state = REEL_GROUP_MOVES_OUT;
        }
        break;
    case REEL_GROUP_MOVES_OUT:
        group->timer--;
        if (group->timer <= 0) {
            group->visible = 0;
            group->strip_fade_timer = 8;
            group->reels_x = 0xB5;
            group->state = REEL_GROUP_FINISHED;
        } else {
            /* out to the left in 10 frames */
            float blend = curve_blend_5pt(0.0f, 0.6f, 0.9f, 0.999f, 1.0f, (float)group->timer / 10.0f);
            group->reels_x = (s32)((1.0f - blend) * -231.0f + blend * 166.0f);
        }
        break;
    case REEL_GROUP_FINISHED:
        finished = 1;
        break;
    }

    return finished;
}

s32 reels_slot_update(void) {
    ReelsSlot *slot = &g_reels_slot;

    switch (slot->state) {
    case REELS_SLOT_PREPARE_GROUP:
        reels_slot_group_init(slot);
        slot->state = REELS_SLOT_RUN_GROUP;
        break;
    case REELS_SLOT_RUN_GROUP:
        if (reels_slot_group_step(slot) == 1) {
            slot->cur_idx++;
            if (slot->cur_idx < slot->count) {
                slot->state = REELS_SLOT_PREPARE_GROUP;
            } else {
                slot->state = REELS_SLOT_FINISHED;
            }
        }
        break;
    case REELS_SLOT_FINISHED:
        reels_slot_commit_result();
        if (g_reels_draw_hook_id != -1) {
            op_func_after_ot3d_free(g_reels_draw_hook_id);
            g_reels_draw_hook_id = -1;
        }
        return 1;
    }
    return 0;
}

void reels_slot_commit_result(void) {
    u8 symbols[12];
    ReelsSlot *slot = &g_reels_slot;
    ReelGroup *group;
    s32 i, j;

    for (i = 0; i < 12; i++) {
        symbols[i] = 0xFF;
    }

    group = slot->groups;
    for (i = 0; i < slot->count; i++, group++) {
        Reel *reel = group->reels;
        s32 place = slot->reel_sets[i] * 3;
        for (j = 0; j < 3; j++, reel++, place++) {
            symbols[place] = reels_slot_get_symbol(reel);
        }
    }

    MsSetReelResult(g_effect_id, symbols, slot->groups[0].time_left, 20.0f);
}

void effect_gs_set_test_always(void) {
    DmaChannel *ch;
    Qword *packet;

    sceGsSyncPath(0, 0);
    ch = sceDmaGetChan(2);

    GS_PACKET_BEGIN(packet, 1);
    GS_PACKET_ADD(packet, SCE_GS_SET_TEST(1, 6, 0, 0, 0, 0, 1, 1), GS_REG_TEST_1);
    GS_PACKET_SEND(ch);
}

void effect_gs_restore_test(void) {
    DmaChannel *ch;
    Qword *packet;

    sceGsSyncPath(0, 0);
    ch = sceDmaGetChan(2);

    GS_PACKET_BEGIN(packet, 1);
    GS_PACKET_ADD(packet, g_GsEnvInitPacket[GS_ENV_TEST], GS_REG_TEST_1);
    GS_PACKET_SEND(ch);
}
