/* --effects: runs effect overlays one after the other, outside the story, and reports which of them end. tests/effects.py
 * brings the game into a battle and starts it again behind an effect that crashes or does not end. */
#include "platform.h"
#include "ffx/effect_overlay.h"
#include "ffx/chr_cmd.h"
#include <stdlib.h>
#include <string.h>

s8 MsBattleGetStatus(void);
int MsEffectCheck(void);
int MsEffectRead(int chr, int effect);
void MsEffectFree(int chr);
int MsEventEffectRead(int effect);
int MsEventEffectStart(int actor);
s8 MsEventEffectGetStat(void);
void MsEventEffectProcess(void);
BtlChr *MsGetChr(int id);

enum { ACTOR = 0, FIGHTERS = 31, PAUSE = 30, CAST_TIME = 60, SIGNAL_TIME = 30, NEXT = 0, READING, RUNNING };
/* states of a character's effect, and of an event effect */
enum { EFFECT_NONE = 0, EFFECT_READ = 1, EFFECT_LOADED = 3, EFFECT_RUNS = 4, EFFECT_OVER = 6, EFFECT_START = 11 };

static int s_State, s_Effect;
static u32 s_Since;

/* The list: numbers and ranges, "3,5-9". Returns the next number, or -1 */
static int nextEffect(void)
{
    static const char *at;
    static int last = -1, end = -1;
    char *stop;

    if (!at) {
        at = ffxOptions.effects;
    }
    if (last < end) {
        return ++last;
    }
    if (!*at) {
        return -1;
    }
    last = end = (int)strtol(at, &stop, 0);
    if (*stop == '-') {
        end = (int)strtol(stop + 1, &stop, 0);
    }
    at = *stop == ',' ? stop + 1 : stop;
    return last;
}

static void heal(void)
{
    int i;

    for (i = 0; i < FIGHTERS; i++) {
        BtlChr *c = MsGetChr(i);

        if (c->chr && c->params.currentHp > 0) {
            c->params.currentHp = c->params.maxHp;
        }
    }
}

/* Effects of weapon attacks wait for marks in the movements of the fighters. Nobody moves here. */
static void signalMovement(int marks)
{
    int i;

    for (i = 0; i < FIGHTERS; i++) {
        MsGetChr(i)->f5C = marks;
    }
}

/* At every vertical blank */
void ffxEffectTest(void)
{
    BtlChr *c;
    int state;

    if (!ffxOptions.effects || ffxVsyncCount < ffxOptions.effectStart || MsBattleGetStatus() != 1) {
        return;
    }
    c = MsGetChr(ACTOR);
    state = ffxOptions.eventEffects ? MsEventEffectGetStat() : c->effectState;
    switch (s_State) {
    case NEXT:
        if (MsEffectCheck() != 0 || MsEventEffectGetStat() != EFFECT_NONE) {
            s_Since = ffxVsyncCount;
        }
        if (ffxVsyncCount - s_Since < PAUSE) {
            break;
        }
        heal();
        s_Effect = nextEffect();
        if (s_Effect < 0) {
            ffxStop("all effects ran");
        }
        s_Since = ffxVsyncCount;
        ffxLog("effect %d: read", s_Effect);
        if (ffxOptions.eventEffects) {
            MsEventEffectRead(s_Effect);
            state = MsEventEffectGetStat();
        } else {
            MsEffectRead(ACTOR, s_Effect);
            state = c->effectState;
            if (state != EFFECT_READ || !c->effectOverlay) {
                c->effectState = state = EFFECT_NONE;
            }
        }
        if (state == EFFECT_NONE) {
            ffxLog("effect %d: no file", s_Effect);
            break;
        }
        s_State = READING;
        break;
    case READING:
        if (ffxOptions.eventEffects && state == EFFECT_LOADED) {
            MsEventEffectStart(ACTOR);
            state = MsEventEffectGetStat();
        } else if (!ffxOptions.eventEffects && c->readPending == 0 && state <= EFFECT_LOADED) {
            c->effectState = EFFECT_START;      /* without the movements that lead to it */
        }
        if (state >= EFFECT_RUNS && state <= EFFECT_OVER) {
            ffxLog("effect %d: started", s_Effect);
            s_Since = ffxVsyncCount;
            s_State = RUNNING;
        }
        break;
    case RUNNING:
        heal();
        if (ffxVsyncCount - s_Since > CAST_TIME) {
            c->fACD = 1;      /* the point in the movement of the actor that many effects wait for */
            signalMovement(ffxVsyncCount / SIGNAL_TIME % 2 ? -1 : 0);
        }
        if (state == EFFECT_OVER) {      /* the battle and the event script do this in the story */
            if (ffxOptions.eventEffects) {
                MsEventEffectProcess();
                state = MsEventEffectGetStat();
            } else {
                MsEffectFree(ACTOR);
                state = c->effectState;
            }
        }
        if (state == EFFECT_NONE) {
            ffxLog("effect %d: ended after %u vertical blanks", s_Effect, ffxVsyncCount - s_Since);
            s_State = NEXT;
            s_Since = ffxVsyncCount;
        }
        break;
    }
    if (s_State != NEXT && ffxVsyncCount - s_Since > ffxOptions.effectTime) {
        ffxLog("effect %d: %s, state %d", s_Effect, s_State == READING ? "does not start" : "does not end", state);
        ffxStop("an effect takes too long");
    }
}
