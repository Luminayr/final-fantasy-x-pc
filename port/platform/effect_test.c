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

enum { ACTOR = 0, FIGHTERS = 31, PAUSE = 30, CAST_TIME = 60, SIGNAL_TIME = 30, MOVE_TIME = 90, HITS = 2, NEXT = 0, READING, RUNNING };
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

/* Effects wait for marks in the movements of the fighters and for the end of a movement.
 * The fighters of this battle lack most of the movements, so time stands in for them. */
static void signalMovement(int marks, int end)
{
    int i;

    for (i = 0; i < FIGHTERS; i++) {
        BtlChr *c = MsGetChr(i);

        c->f5C = marks;
        if (end && c->chr) {
            c->chr->vm.b2A = 0;
        }
    }
}

static void setTargets(void)
{
    BattleCommand *command = MsGetChrCommand2(ACTOR);
    int i;

    MsGetChr(ACTOR)->fA80 = (s32)ffxOptions.effectTargets;
    if (command) {
        command->actions[command->actionIndex].targets = (s32)ffxOptions.effectTargets;
    }
    for (i = 0; i < FIGHTERS; i++) {
        BtlChr *c = MsGetChr(i);

        c->effectTargetFlag = ffxOptions.effectTargets >> i & 1;
        if (c->effectTargetFlag) {      /* effects of attacks with several hits have one part for each */
            BtlDamageSlot *hits = &c->damage[0];

            hits->id = ACTOR;
            hits->sub = MsGetChrCommand(ACTOR)->actionIndex;
            hits->first = 0;
            hits->count = HITS;
        }
    }
}

/* Effects of aeons and bosses expect their fighter. The one who acts stands in for all that are not in this battle. */
static void fillFighters(int fill)
{
    static u32 filled;
    int i;

    for (i = 0; i < FIGHTERS; i++) {
        BtlChr *c = MsGetChr(i);

        if (fill && !c->chr) {
            c->chr = MsGetChr(ACTOR)->chr;
            filled |= 1u << i;
        } else if (!fill && filled >> i & 1) {
            c->chr = 0;
            filled &= ~(1u << i);
        }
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
        setTargets();
        fillFighters(1);
        s_State = READING;
        break;
    case READING:
        if (ffxOptions.eventEffects && state == EFFECT_LOADED) {
            MsEventEffectStart(ACTOR);
            state = MsEventEffectGetStat();
        } else if (!ffxOptions.eventEffects && c->readPending == 0 && state <= EFFECT_LOADED) {
            setTargets();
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
            signalMovement(ffxVsyncCount / SIGNAL_TIME % 2 ? -1 : 0, ffxVsyncCount % MOVE_TIME == 0);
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
            fillFighters(0);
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
