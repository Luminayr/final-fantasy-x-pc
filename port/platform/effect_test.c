/* --effects: runs effect overlays one after the other, outside the story, and reports which of them end. tests/effects.py
 * brings the game into a battle and starts it again behind an effect that crashes or does not end. */
#include "platform.h"
#include "game_libc.h"
#include "ffx/effect_overlay.h"
#include "ffx/chr_cmd.h"
#include "ffx/globals.h"
#include "game_libc_end.h"
#include <stdlib.h>
#include <string.h>

s8 MsBattleGetStatus(void);
void AtelSetEffectFlag(int flag);
int MsEffectCheck(void);
int MsEffectRead(int chr, int effect);
int MsDamageCheckDeath(int a, int b, int c, int d);
void MsEffectFree(int chr);
void MsEffectForceFree(int effect);
int MsEventEffectRead(int effect);
int MsEventEffectStart(int actor);
s8 MsEventEffectGetStat(void);
void MsEventEffectProcess(void);
BtlChr *MsGetChr(int id);
int MsSetChrPos(int id, float *pos);
float Ch_GetRot(struct Chr *chr);
struct Chr *MsGetWeaponHandle(int id, int n);
s32 MsGetChrModelID(int arg);
float Sg_GetSuimen(void);
extern s32 g_MsEventEffectCounter;

#define ACTOR ((int)ffxOptions.effectActor)
/* The key of an effect holds a serial number. As the 17th of a fighter, a key looks like the address of a function (0x100200),
 * and an overlay that treats it as a pointer goes wrong. */
enum { LATE_SERIAL = 16 };
enum { PARTY = 7, FIRST_ENEMY = 20, FIGHTERS = 31, PAUSE = 30, CAST_TIME = 60, SIGNAL_TIME = 30, MOVE_TIME = 90, FLAG_TIME = 180, GAME_OVER_TIME = 600, FLAGS = 30, HITS = 2, NEXT = 0, READING, RUNNING };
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
static void signalMovement(int marks)
{
    int i;

    for (i = 0; i < FIGHTERS; i++) {
        MsGetChr(i)->motionSignals = marks;
    }
}

static void setTargets(void)
{
    BattleCommand *command = MsGetChrCommand2(ACTOR);
    int i, first = 0;

    MsGetChr(ACTOR)->targets = (s32)ffxOptions.effectTargets;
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
            if (!first) {
                first = i;
            }
        }
    }
    MsGetChr(ACTOR)->effectVar = first;     /* Regurgitate: the one who was swallowed */
    MsGetChr(ACTOR)->params.summonerId = ACTOR < PARTY ? ACTOR : 0;
}

/* Effects of aeons and bosses expect their fighter. Others stand in for those that are not in this battle, each for as few as
 * possible, because an effect keeps one copy of a model for each character. */
static struct Chr *s_StandIns[FIGHTERS];
static int s_StandInCount;

static void fillFighters(int fill)
{
    static u32 filled;
    int i, k;

    if (fill) {
        s_StandInCount = 0;
        for (i = 0; i < FIGHTERS; i++) {
            struct Chr *chr = MsGetChr(i)->chr;

            for (k = 0; k < s_StandInCount && s_StandIns[k] != chr; k++) {
            }
            if (chr && k == s_StandInCount) {
                s_StandIns[s_StandInCount++] = chr;
            }
        }
    }
    for (i = 0, k = s_StandInCount; i < FIGHTERS; i++) {
        BtlChr *c = MsGetChr(i);

        if (fill && !c->chr) {
            c->chr = s_StandIns[--k];
            filled |= 1u << i;
            if (k == 0) {
                k = s_StandInCount;
            }
        } else if (!fill && filled >> i & 1) {
            c->chr = 0;
            filled &= ~(1u << i);
        }
    }
}

/* For AtelGetCharHandleFromBindPC: effects of scenes ask for characters that the event script brought in. */
struct Chr *ffxTestCharacter(int id)
{
    return ffxOptions.effects && s_State != NEXT && s_StandInCount ? s_StandIns[id % s_StandInCount] : 0;
}

/* For opus_get_chr_status_index_by_chrno: the same for effects that name a character by its number */
int ffxTestStatusIndex(int key)
{
    int i, count = 0, at = 0;

    if (!ffxTestCharacter(0)) {
        return -1;
    }
    for (i = 0; i < OP_EXTRA_HANDLES; i++) {
        count += owu_chr_status[i].chr != 0;
    }
    for (i = 0; i < OP_EXTRA_HANDLES && count; i++) {
        if (owu_chr_status[i].chr && at++ == key % count) {
            return i;
        }
    }
    return -1;
}

/* The last one who got a movement from an effect, and when. It lasts at least MOVE_TIME: Blast Punch starts a particle again
 * whose node must have left the list by then, and with a short movement it loops for ever, on the PS2 too. */
static struct Chr *s_Moving;
static u32 s_MoveStart;

/* For MsEffectSetMotion: effects of monsters set movements that the one who acts does not have. */
int ffxTestMotion(struct Chr *chr, int frames)
{
    int i;

    if (!ffxOptions.effects || s_State == NEXT) {
        return frames;
    }
    s_Moving = chr;
    s_MoveStart = ffxVsyncCount;
    if (frames > 0) {
        return frames;
    }
    chr->vm.waitMotion = 1;
    for (i = 0; i < FIRST_ENEMY + 8; i++) {
        if (MsGetChr(i)->chr == chr) {
            MsGetChr(i)->motionNotStarted = 0;     /* otherwise nobody waits for it, and a script that repeats it never pauses */
        }
    }
    return MOVE_TIME / 2;
}

/* Ch_GetWaitMotion for effects. In the test, movements end at fixed times. Only effects see this: the scripts of the fighters
 * would start the next movement at once. */
s8 ffxEffectWaitMotion(struct Chr *chr)
{
    static u32 asked, vsync;

    if (ffxOptions.effects && s_State == RUNNING && chr == s_Moving && ffxVsyncCount - s_MoveStart < MOVE_TIME) {
        return 1;
    }
    if (!ffxOptions.effects || s_State != RUNNING || ffxVsyncCount - s_Since <= CAST_TIME || ffxVsyncCount % MOVE_TIME >= 4) {
        return Ch_GetWaitMotion(chr);
    }
    if (vsync != ffxVsyncCount) {
        vsync = ffxVsyncCount;
        asked = 0;
    }
    return asked++ < 200 ? 0 : 1;      /* some scripts repeat a movement until something else happens */
}

/* MsGetWeaponHandle for effects: a stand-in for a weapon that has no model */
struct Chr *ffxEffectWeapon(int id, int hand)
{
    struct Chr *weapon = MsGetWeaponHandle(id, hand);

    return weapon || hand ? weapon : ffxTestCharacter(id);
}

static u32 s_ModelsAsked;

/* MsGetChrModelID for effects: Power Wave looks for the fighters it belongs to by their models. The first enemy is each of them
 * in turn. */
s32 ffxEffectModel(int id)
{
    static const s32 models[] = {0x1084, 0x10AD, 0x10AE};

    return ffxOptions.effects && s_State != NEXT && id == FIRST_ENEMY ? models[s_ModelsAsked++ % 3] : MsGetChrModelID(id);
}

/* Sg_GetSuimen for effects: Geosgaeno sinks until it is under water, and this battle has none. */
float ffxEffectWaterLevel(void)
{
    return ffxOptions.effects && s_State != NEXT ? -1000.0f : Sg_GetSuimen();
}

/* The pictures of Game Over run until the battle ends them, and only as effects of an event. */
static int isGameOver(int effect)
{
    return effect == 0x29E || effect == 0x29F || effect == 0x2C8 || effect == 0x2C9;
}

static int asEvent(void)
{
    return ffxOptions.eventEffects || isGameOver(s_Effect);
}

/* In a battle, the one who acts returns to the own place. Without that, one effect after the other moves the actor, at last out
 * of the arena, where Slice & Dice looks for the way back to it and does not find any. */
static void returnToPlaces(void)
{
    static struct { struct Chr *chr; float at[4], rotation; } places[FIGHTERS];
    int i;

    for (i = 0; i < FIGHTERS; i++) {
        struct Chr *chr = MsGetChr(i)->chr;

        if (chr && places[i].chr != chr) {
            places[i].chr = chr;
            MsGetChrPos(i, places[i].at);
            places[i].rotation = Ch_GetRot(chr);
        } else if (chr) {
            MsSetChrPos(i, places[i].at);
            Ch_SetRot(chr, places[i].rotation);
        }
    }
}

/* For the test of a lost battle: the party dies as from a hit of the first enemy. */
static void loseBattle(void)
{
    int i;

    for (i = 0; i < PARTY; i++) {
        BtlChr *c = MsGetChr(i);

        if (c->chr && c->inUse != 0 && c->condition.bytes.death == 0) {
            c->params.currentHp = 0;
            MsDamageCheckDeath(FIRST_ENEMY, i, 0, 0);
        }
    }
}

/* At every vertical blank */
void ffxEffectTest(void)
{
    BtlChr *c;
    int state;

    if (ffxOptions.loseBattle && ffxVsyncCount >= ffxOptions.effectStart && MsBattleGetStatus() == 1) {
        loseBattle();
    }
    if (!ffxOptions.effects || ffxVsyncCount < ffxOptions.effectStart || MsBattleGetStatus() != 1) {
        return;
    }
    c = MsGetChr(ACTOR);
    state = asEvent() ? MsEventEffectGetStat() : c->effectState;
    switch (s_State) {
    case NEXT:
        if (MsEffectCheck() != 0 || MsEventEffectGetStat() != EFFECT_NONE) {
            s_Since = ffxVsyncCount;
        }
        if (ffxVsyncCount - s_Since < PAUSE) {
            break;
        }
        heal();
        AtelAllClearEffectFlag();
        returnToPlaces();
        c->magicEffectSerial = g_MsEventEffectCounter = LATE_SERIAL;
        s_ModelsAsked = 0;
        s_Effect = nextEffect();
        if (s_Effect < 0) {
            ffxStop("all effects ran");
        }
        s_Since = ffxVsyncCount;
        ffxLog("effect %d: read", s_Effect);
        if (asEvent()) {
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
        if (asEvent() && state == EFFECT_LOADED) {
            MsEventEffectStart(ACTOR);
            state = MsEventEffectGetStat();
        } else if (!asEvent() && c->readPending == 0 && state <= EFFECT_LOADED) {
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
        if (isGameOver(s_Effect) && ffxVsyncCount - s_Since == GAME_OVER_TIME) {
            MsEffectForceFree(s_Effect == 0x2C9 ? 0x29F : s_Effect);
            state = MsEventEffectGetStat();
        }
        if (ffxVsyncCount - s_Since > CAST_TIME) {
            c->reflectDone = 1;      /* the point in the movement of the actor that many effects wait for */
            signalMovement(ffxVsyncCount / SIGNAL_TIME % 2 ? -1 : 0);
            if ((ffxVsyncCount - s_Since) % FLAG_TIME == 0 && (ffxVsyncCount - s_Since) / FLAG_TIME <= FLAGS) {
                AtelSetEffectFlag((ffxVsyncCount - s_Since) / FLAG_TIME - 1);      /* an event script steers its effect with these */
            }
        }
        if (state == EFFECT_OVER) {      /* the battle and the event script do this in the story */
            if (asEvent()) {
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
