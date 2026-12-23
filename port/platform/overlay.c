/* Battle and event effects are programs of their own: the game reads one from the disc to 0x01B00000 and calls it through
 * the table at its start. On the disc they are code for the EE. Until the sources in overlays/ are part of this program,
 * every effect is the same one, which shows nothing and ends at once. */
#include "platform.h"
#include "ffx/effect_overlay.h"

void MsEffectReady(int key, int endMotion);
void MsEffectTerminate(int key);

enum { IDLE, STARTED, READY };
static int s_File, s_Key, s_State;

static int start(int key)
{
    ffxLog("effect overlay %d is not part of this program: effect %08X ends at once", s_File, key);
    FFX_STUB("effect overlay", "the effect is not shown and does nothing");
    s_Key = key;
    s_State = STARTED;
    return 0;
}

static int release(int unused)
{
    (void)unused;
    s_State = IDLE;
    return 0;
}

static void beforeCamera(int unused)
{
    (void)unused;
}

/* The game expects both reports, in this order. Event scripts look at the state between them once per frame. */
static void drawPass(int unused)
{
    (void)unused;
    if (s_State == STARTED) {
        s_State = READY;
        MsEffectReady(s_Key, 1);
    } else if (s_State == READY) {
        s_State = IDLE;
        MsEffectTerminate(s_Key);
    }
}

static void nothing(void)
{
}

BattleEffectOverlay *ffxEffectOverlay(int file)
{
    static BattleEffectOverlay overlay;
    unsigned i;

    overlay = (BattleEffectOverlay){ start, release, { 0 }, beforeCamera, drawPass };
    overlay.callback08.withoutResult = nothing;
    for (i = 0; i < 2; i++) {
        overlay.callbacks14[i].withoutResult = nothing;
    }
    for (i = 0; i < 8; i++) {
        overlay.callbacks20[i].withoutResult = nothing;
    }
    s_File = file;
    s_State = IDLE;
    return &overlay;
}
