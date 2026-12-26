#include "common.h"
#include "externs.h"


extern int TkGetControlerHist(s32, s32, s32);
extern u16 TkGetControlerReptHist(s32, s32, s32);
extern u16 TkGetControlerTrigHist(s32, s32, s32);
extern s32 TkGetLastSyncVCounter(void);

/* Joins the history of both pads over the frames that TkGetLastSyncVCounter counts. */
void effect_controller_poll_history(void) {
    s32 i;
    s32 j;
    s32 frames;

    frames = TkGetLastSyncVCounter();
    for (i = 0; i < 2; i++) {
        u16 held = 0;
        u16 repeated = 0;
        u16 triggered = 0;

        for (j = 1 - frames; j <= 0; j++) {
            held |= TkGetControlerHist(i, 0, j);
            repeated |= TkGetControlerReptHist(i, 0, j);
            triggered |= TkGetControlerTrigHist(i, 0, j);
        }
        g_pad_held[i] = held;
        g_pad_rept[i] = repeated;
        g_pad_trig[i] = triggered;
    }
}
