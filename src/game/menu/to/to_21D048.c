/* tu_244 0x21d048-0x21f9a8: low; ~TOBtlMakeStatusBuff (config/tu_map.tsv) */
/* Target selection of the battle menu, with some gauges and values. From the targeting flags of the command and the
 * state of each character it builds the groups that can be chosen and moves the target cursor with the pad; on a
 * change of side it picks the target by direction and distance. It also saves and restores the menu cursor positions
 * per character, and draws the enemy Overdrive gauges, the damage numbers and the HP, MP and Overdrive plate. */
#include "common.h"
#include "ffx/menu_queue.h"
#include "ffx/menu_to_ext.h"
#include "ffx/menu_caption.h"
#include "ffx/menu_layout.h"
#include "ffx/menu_aeon.h"
#include "ffx/menu_popup.h"
#include "ffx/menu_panel.h"
#include "ffx/battle_fx_ext.h"
#include "ffx/globals.h"
#include "ffx/op_pad.h"
#include "ffx/btl_menu_window.h"
#include "ffx/battle_codes.h"
#include "ffx/menu_screens.h"


int MsGetStatusThreat(int id);
void MsGetChrGroundPos(int id, int *x, int *y);
void TOMkpSetEnvSubFont(void);
void TOMakePktBtlDamageNumRGBA(int digit, int x, int y, u8 r, u8 g, u8 b, u8 a);
void TOMakePktBtlIconA(int icon, int x, int y, u8 a);

enum { ENEMY_LIMIT_BAR_COUNT = 8, CURSOR_QUEUE_SIZE = 4 };

/* Text ids of the statuses of a character, for the status window; returns their number. */
int TOBtlMakeStatusBuff(int chr, u16 *textIds)
{
    int count = 0;
    int i;
    int bits = MsMenuBitStatus(chr);
    u8 *turns;

    for (i = 0; i <= BTL_ST_THREATEN; i++) {
        if (i == BTL_ST_THREATEN) {
            if (MsGetStatusThreat(chr) == 1) {
                textIds[count] = BTL_TEXT_STATUS + BTL_ST_THREATEN;
                count++;
            }
        } else if ((bits >> i) & 1) {
            textIds[count] = i + BTL_TEXT_STATUS;
            count++;
        }
    }
    turns = MsMenuCountStatus(chr);
    for (i = 0; i < BTL_TIMED_COUNT; i++) {
        if (turns[i] != 0) {
            textIds[count] = i + BTL_TEXT_TIMED_STATUS;
            count++;
        }
    }
    bits = MsMenuBitStatus2(chr);
    for (i = 0; i <= BTL_ST2_DOOM; i++) {
        if ((bits >> i) & 1) {
            textIds[count] = i + BTL_TEXT_STATUS2;
            count++;
        }
    }
    return count;
}

void TOBtlDrawStatusLimitGauge(int fillW, int x, int y)
{
    V4Rect4 frameRect;
    V4Rect4 fillRect;

    frameRect.v[0] = x;
    frameRect.v[1] = y;
    frameRect.v[2] = g_TOBtlGaugeFrameW;
    frameRect.v[3] = g_TOBtlGaugeFrameH;
    fillRect.v[0] = x + g_TOBtlGaugeFillOfsX - 1;
    fillRect.v[1] = y + g_TOBtlGaugeFillOfsY;
    fillRect.v[2] = g_TOBtlGaugeFillW;
    fillRect.v[3] = g_TOBtlGaugeFillH;
    TOMakePktBoxXYWHRGBA(frameRect.v[0], frameRect.v[1], frameRect.v[2], frameRect.v[3], 0, 0, 0, 0x80);
    if (g_TOBtlGaugeFillW != 0 && fillW != 0) {
        if (fillW >= g_TOBtlGaugeFillW) {
            TOMakePktBoxXYWHRGBA(fillRect.v[0], fillRect.v[1], fillRect.v[2], fillRect.v[3], 0xF7, 0x79, 0x2E, 0x80);
        } else {
            TODrawBoxXYWHC2FW(fillRect.v[0], fillRect.v[1], fillW, fillRect.v[3], 0x808AF8FF, 0x801777E3, fillRect.v[2]);
        }
    }
}

void TOBtlInitEnemyLimit(void)
{
    int i;

    memset(g_TOBtlEnemyLimitBars, 0, ENEMY_LIMIT_BAR_COUNT * sizeof(BtlLimitBar));
    for (i = 0; i < g_TOBtlEnemyCount; i++) {
        if (g_TOBtlEnemyIds[i] != BTL_CHR_NONE && MsGetChrLimitBarFlag(g_TOBtlEnemyIds[i]) == 1) {
            int cur = MsGetChrLimitGauge(g_TOBtlEnemyIds[i]);
            int max = MsGetChrLimitGaugeMax(g_TOBtlEnemyIds[i]);
            int barWidth = (cur * g_TOBtlGaugeFillW) / max;

            g_TOBtlEnemyLimitBars[i].targetWidth = barWidth;
            g_TOBtlEnemyLimitBars[i].width = barWidth;
        }
    }
}

void TOBtlCtrlEnemyLimit(void)
{
    int i;

    for (i = 0; i < g_TOBtlEnemyCount; i++) {
        if (g_TOBtlEnemyIds[i] != BTL_CHR_NONE && MsGetChrLimitBarFlag(g_TOBtlEnemyIds[i]) == 1) {
            if (MsGetChrLimitGaugeMax(g_TOBtlEnemyIds[i]) > 0) {
                int cur = MsGetChrLimitGauge(g_TOBtlEnemyIds[i]);
                int max = MsGetChrLimitGaugeMax(g_TOBtlEnemyIds[i]);

                g_TOBtlEnemyLimitBars[i].targetWidth = (cur * g_TOBtlGaugeFillW) / max;
            } else {
                g_TOBtlEnemyLimitBars[i].targetWidth = 0;
            }
            if (g_TOBtlEnemyLimitBars[i].width < g_TOBtlEnemyLimitBars[i].targetWidth) {
                g_TOBtlEnemyLimitBars[i].width += 6;
            }
            if (g_TOBtlEnemyLimitBars[i].width > g_TOBtlEnemyLimitBars[i].targetWidth) {
                g_TOBtlEnemyLimitBars[i].width = g_TOBtlEnemyLimitBars[i].targetWidth;
            }
        }
    }
}

void TOBtlDrawEnemyLimit(void)
{
    int x;
    int y;
    int i;

    TOMakePktScissor(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
    for (i = 0; i < g_TOBtlEnemyCount; i++) {
        if (g_TOBtlEnemyIds[i] != BTL_CHR_NONE && MsGetChrLimitBarFlag(g_TOBtlEnemyIds[i]) == 1) {
            MsGetChrGroundPos(g_TOBtlEnemyIds[i], &x, &y);
            TOBtlDrawStatusLimitGauge(g_TOBtlEnemyLimitBars[i].width, x - g_TOBtlGaugeFillW / 2, y);
        }
    }
}

void TOBtlInitChrNum(void)
{
    u16 *ids;
    int i;

    ids = TOGetSaveWindow(0, BTL_WINDOW_ALLIES, &g_TOBtlAllyCount);
    for (i = 0; i < g_TOBtlAllyCount; i++) {
        g_TOBtlAllyIds[i] = ids[i];
    }
    ids = TOGetSaveWindow(0, BTL_WINDOW_ENEMIES, &g_TOBtlEnemyCount);
    for (i = 0; i < g_TOBtlEnemyCount; i++) {
        g_TOBtlEnemyIds[i] = ids[i];
    }
}

void TOBtlLoadTargetLists(void)
{
    u16 *ids;
    int i;

    ids = TOGetSaveWindow(0, BTL_WINDOW_ALLIES, &g_TOBtlAllyCount);
    for (i = 0; i < g_TOBtlAllyCount; i++) {
        g_TOBtlAllyIds[i] = ids[i];
    }
    ids = TOGetSaveWindow(0, BTL_WINDOW_ENEMIES, &g_TOBtlEnemyCount);
    for (i = 0; i < g_TOBtlEnemyCount; i++) {
        g_TOBtlEnemyIds[i] = ids[i];
    }
}

void TOBtlInitTargetWork(int owner, int commandId)
{
    BattleMenuWindow *window;

    memset(&toTarget, 0, sizeof(toTarget));
    toTarget.owner = owner;
    toTarget.commandId = commandId;
    window = &g_TOBtlMenuWindowStack[g_BtlActionDepth];
    window->cursor = 0;
    window->targetMask = 0;
}

int TOBtlMakeTargetListBit(void)
{
    int i;

    for (i = 0; i < g_TOBtlAllyCount; i++) {
        toTarget.allyMask |= 1 << g_TOBtlAllyIds[i];
    }
    for (i = 0; i < g_TOBtlEnemyCount; i++) {
        toTarget.enemyMask |= 1 << g_TOBtlEnemyIds[i];
    }
    toTarget.participantMask = toTarget.allyMask | toTarget.enemyMask;
    return g_TOBtlAllyCount + g_TOBtlEnemyCount;
}

void TOBtlMakeTargetGroupBit(void)
{
    u8 *textBase;
    BattleActionData *command = MsGetComData(toTarget.commandId, &textBase);
    s32 *groups = toTarget.groups;
    int mode;
    int i;

    memset(groups, 0, sizeof(toTarget.groups));
    mode = (command->targeting >> TARGETING_MODE) & 3;
    toTarget.groupMode = mode;
    switch (mode) {
    case TARGET_MODE_SINGLE:
        for (i = 0; i < BTL_MON_END; i++) {
            if ((toTarget.participantMask >> i) & 1) {
                groups[i] = 1 << i;
            }
        }
        break;
    case TARGET_MODE_SIDE:
        toTarget.groups[0] = toTarget.allyMask;
        toTarget.groups[BTL_MON_TOP] = toTarget.enemyMask;
        break;
    case TARGET_MODE_GROUP:
        for (i = 0; i < BTL_MON_TOP; i++) {
            if ((toTarget.allyMask >> i) & 1) {
                groups[MsGetChrGroup(i)] |= 1 << i;
            }
        }
        for (i = BTL_MON_TOP; i < BTL_MON_END; i++) {
            if ((toTarget.enemyMask >> i) & 1) {
                int group = MsGetChrGroup(i) + BTL_MON_TOP;

                toTarget.groups[group] |= 1 << i;
            }
        }
        break;
    case TARGET_MODE_SELF:
        groups[toTarget.owner] = 1 << toTarget.owner;
        break;
    }
}

void TOBtlMakeTargetChrStatusBit(void)
{
    int i;

    toTarget.cursorMask = 0;
    toTarget.event1Mask = 0;
    toTarget.event0Mask = 0;
    toTarget.rangeMask = 0;
    toTarget.aliveMask = 0;
    for (i = 0; i < BTL_MON_END; i++) {
        if ((toTarget.participantMask >> i) & 1) {
            if (MsGetChrCursorFlag(i) == 1) {
                toTarget.cursorMask |= 1 << i;
            }
            switch (MsGetChrEventFlag(i, toTarget.commandId)) {
            case 0:
                toTarget.event0Mask |= 1 << i;
                break;
            case 1:
                toTarget.event1Mask |= 1 << i;
                break;
            case 2:
                break;
            }
            if (MsGetChrDist(i) == 0) {
                toTarget.rangeMask |= 1 << i;
            }
            if (MsGetChrStatDeath(i) == 0) {
                toTarget.aliveMask |= 1 << i;
            }
        }
    }
}

void TOBtlMakeTargetCommandBit(void)
{
    u8 *textBase;
    BattleActionData *command = MsGetComData(toTarget.commandId, &textBase);

    if ((command->targeting >> TARGETING_DEAD) & 1) {
        toTarget.aliveMask = 0xFFFFFFFF;
    }
    toTarget.rangeMask = 0xFFFFFFFF;
    if ((command->targeting >> TARGETING_EVENT_CHR) & 1) {
        toTarget.eventMask |= toTarget.event1Mask;
    }
    if ((command->targeting >> TARGETING_NORMAL_CHR) & 1) {
        toTarget.eventMask |= toTarget.event0Mask;
    }
    if ((command->targeting >> TARGETING_ENEMIES) & 1) {
        toTarget.preferredSideMask = 0xFFF00000;
    } else {
        toTarget.preferredSideMask = 0xFFFFF;
    }
    if (((command->targeting >> TARGETING_SWITCH_SIDE) & 1) == 1) {
        toTarget.switchSideMask = 0xFFFFFFFF;
    } else {
        toTarget.switchSideMask = 0;
    }
}

/* The buttons that move the target cursor, for each MsBattleCursorType */
enum { TARGET_PAD_PREVIOUS = 0, TARGET_PAD_NEXT = 1, TARGET_PAD_SIDE = 2, TARGET_PAD_SIDE_2 = 3 };
typedef struct {
    u16 v[4][4];
} PadDirTbl;

extern PadDirTbl g_TOBtlTargetPadMasks;

int TOBtlSearchRevNearTarget(void);
void MsSetBtlTarget(int chr, int mask);
void MsResetBtlTarget(int chr);

int TOBtlMakeTargetTargetBit(void)
{
    u8 *textBase;
    BattleActionData *command;
    int i;
    int mask;
    BattleMenuWindow *windows;

    memset(toTarget.allyGroups, 0, sizeof(toTarget.allyGroups));
    memset(toTarget.enemyGroups, 0, sizeof(toTarget.enemyGroups));
    command = MsGetComData(toTarget.commandId, &textBase);
    toTarget.eligibleMask = toTarget.cursorMask & toTarget.eventMask & toTarget.aliveMask & toTarget.rangeMask;
    toTarget.allyCount = 0;
    toTarget.enemyCount = 0;
    switch (toTarget.groupMode) {
    case TARGET_MODE_SINGLE:
        for (i = 0; i < g_TOBtlAllyCount; i++) {
            mask = toTarget.eligibleMask & toTarget.groups[g_TOBtlAllyIds[i]];
            if (mask != 0) {
                toTarget.allyGroups[toTarget.allyCount++] = mask;
            }
        }
        for (i = 0; i < g_TOBtlEnemyCount; i++) {
            mask = toTarget.eligibleMask & toTarget.groups[g_TOBtlEnemyIds[i]];
            if (mask != 0) {
                toTarget.enemyGroups[toTarget.enemyCount++] = mask;
            }
        }
        break;
    case TARGET_MODE_SIDE:
        if (toTarget.eligibleMask & toTarget.groups[0]) {
            toTarget.allyGroups[0] = toTarget.eligibleMask & toTarget.groups[0];
            toTarget.allyCount = 1;
        }
        if (toTarget.eligibleMask & toTarget.groups[BTL_MON_TOP]) {
            toTarget.enemyGroups[0] = toTarget.eligibleMask & toTarget.groups[BTL_MON_TOP];
            toTarget.enemyCount = 1;
        }
        break;
    case TARGET_MODE_GROUP:
        for (i = 0; i < 8; i++) {
            if (toTarget.eligibleMask & toTarget.groups[i]) {
                toTarget.allyGroups[toTarget.allyCount++] = toTarget.eligibleMask & toTarget.groups[i];
            }
        }
        for (i = 0; i < 8; i++) {
            if (toTarget.eligibleMask & toTarget.groups[i + BTL_MON_TOP]) {
                toTarget.enemyGroups[toTarget.enemyCount++] = toTarget.eligibleMask & toTarget.groups[i + BTL_MON_TOP];
            }
        }
        break;
    case TARGET_MODE_SELF:
        if (toTarget.owner < BTL_MON_TOP) {
            toTarget.allyGroups[0] = 1 << toTarget.owner;
            toTarget.allyCount = 1;
        }
        if (toTarget.owner >= BTL_MON_TOP && toTarget.owner < BTL_MON_END) {
            toTarget.enemyGroups[0] = 1 << toTarget.owner;
            toTarget.enemyCount = 1;
        }
        break;
    }

    toTarget.cursor = 0;
    if ((command->targeting >> TARGETING_ENEMIES) & 1) {
        toTarget.side = TARGET_SIDE_ENEMIES;
        toTarget.activeGroups = toTarget.enemyGroups;
        toTarget.groupCount = toTarget.enemyCount;
    } else {
        toTarget.side = TARGET_SIDE_ALLIES;
        toTarget.groupCount = toTarget.allyCount;
        toTarget.activeGroups = toTarget.allyGroups;
        if (toTarget.groupMode == TARGET_MODE_SINGLE) {
            for (i = 0; i < toTarget.groupCount; i++) {
                if (toTarget.activeGroups[i] == (1 << toTarget.owner)) {
                    toTarget.cursor = i;
                    break;
                }
            }
        }
    }

    if ((command->targeting >> TARGETING_SWITCH_SIDE) & 1) {
        toTarget.canSwitchSide = 1;
    } else {
        toTarget.canSwitchSide = 0;
    }

    toTarget.selectedMask = toTarget.activeGroups[toTarget.cursor];
    if (toTarget.groupMode == TARGET_MODE_SINGLE || toTarget.groupMode == TARGET_MODE_SELF) {
        for (i = 0; i < BTL_MON_END; i++) {
            if ((toTarget.selectedMask >> i) & 1) {
                toTarget.selectedId = i;
            }
        }
    } else {
        toTarget.selectedId = BTL_CHR_NONE;
    }

    windows = g_TOBtlMenuWindowStack;
    windows[g_BtlActionDepth].targetMask = toTarget.selectedMask;
    windows[g_BtlActionDepth].targetSide = toTarget.side;
    windows[g_BtlActionDepth].targetMode = toTarget.groupMode;
    windows[g_BtlActionDepth].cursor = toTarget.cursor;
    NO_RESULT;
}

void _TOBtlGetTargetPad(BattleMenuWindow *window)
{
    PadDirTbl padMasks = g_TOBtlTargetPadMasks;
    int cursorType;
    s16 previousCursor;
    s16 previousSide;
    int i;
    BattleMenuWindow *windows;

    cursorType = MsBattleCursorType() & 0xFF;
    previousCursor = toTarget.cursor;
    previousSide = toTarget.side;
    if (toPad.repeat & padMasks.v[cursorType][TARGET_PAD_PREVIOUS]) {
        toTarget.cursor--;
    }
    if (toPad.repeat & padMasks.v[cursorType][TARGET_PAD_NEXT]) {
        toTarget.cursor++;
    }
    if (toTarget.cursor < 0) {
        toTarget.cursor = toTarget.groupCount - 1;
    }
    if (toTarget.cursor >= toTarget.groupCount) {
        toTarget.cursor = 0;
    }
    if ((toPad.trigger & padMasks.v[cursorType][TARGET_PAD_SIDE]) || (toPad.trigger & padMasks.v[cursorType][TARGET_PAD_SIDE_2])) {
        if (toTarget.canSwitchSide == 1) {
            if (toTarget.side == TARGET_SIDE_ALLIES) {
                if (toTarget.enemyCount > 0) {
                    s16 old = toTarget.cursor;
                    toTarget.groupCount = toTarget.enemyCount;
                    toTarget.activeGroups = toTarget.enemyGroups;
                    toTarget.cursor = TOBtlSearchRevNearTarget();
                    toTarget.previousCursor = old;
                    toTarget.side = TARGET_SIDE_ENEMIES;
                }
            } else {
                if (toTarget.allyCount > 0) {
                    s16 old = toTarget.cursor;
                    toTarget.groupCount = toTarget.allyCount;
                    toTarget.activeGroups = toTarget.allyGroups;
                    toTarget.cursor = TOBtlSearchRevNearTarget();
                    toTarget.previousCursor = old;
                    toTarget.side = TARGET_SIDE_ALLIES;
                }
            }
        }
    }
    if (toTarget.cursor != previousCursor || toTarget.side != previousSide) {
        SndPlayClick(BTL_SE_CURSOR);
    }
    toTarget.selectedMask = toTarget.activeGroups[toTarget.cursor];
    if (toTarget.groupMode == TARGET_MODE_SINGLE || toTarget.groupMode == TARGET_MODE_SELF) {
        for (i = 0; i < BTL_MON_END; i++) {
            if ((toTarget.selectedMask >> i) & 1) {
                toTarget.selectedId = i;
            }
        }
    } else {
        toTarget.selectedId = BTL_CHR_NONE;
    }
    windows = g_TOBtlMenuWindowStack;
    windows[g_BtlActionDepth].cursor = toTarget.cursor;
    windows[g_BtlActionDepth].targetMask = toTarget.selectedMask;
    windows[g_BtlActionDepth].targetSide = toTarget.side;
    MsSetBtlTarget(toTarget.owner, toTarget.selectedMask);
    if (toPad.trigger & OP_PAD_CROSS) {
        MsResetBtlTarget(window->owner);
        TOBtlSetPrevAction();
        SndPlayClick(BTL_SE_CANCEL);
    } else if (toPad.trigger & OP_PAD_CIRCLE) {
        /* Bug of the original: the result is 0 or 1, so if nothing opens (0) the sound is that of a success too. */
        if (TOBtlSetNextAction(window->owner, BTL_COMMAND_DOUBLECAST_SECOND) >= 0) {
            SndPlayClick(BTL_SE_CURSOR);
        } else {
            SndPlayClick(BTL_SE_ERROR);
        }
    }
}

extern double sqrt(double);
extern double acos(double);

static inline float btlVecDot(const float *a, const float *b)
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static inline void btlVecSub(float *out, const float *a, const float *b)
{
    out[0] = a[0] - b[0];
    out[1] = a[1] - b[1];
    out[2] = a[2] - b[2];
}

/* Position of a fighter, seen from origin */
static inline void btlOffsetToChr(int chr, const float *origin, float *offset)
{
    MsGetChrBtlPos(chr, offset);
    offset[0] -= origin[0];
    offset[1] -= origin[1];
    offset[2] -= origin[2];
}

/* When the cursor changes sides: the group with the smallest product of its angle to the line between the centers of the
 * two sides, seen from the selected fighter, and its distance (1 for the nearest). In the first group the last member counts.
 * A center is the sum over the fighters divided by the number of groups, so it is right only with one fighter in each group
 * (for the enemies also if some of them are near: these are counted one by one).
 * Bug of the original: the side to search comes from selectedId (0021E76C to 0021E774), not from the side the cursor goes to.
 * With a whole side or group selected it is BTL_CHR_NONE and counts as an enemy, so allyGroups (0021E900) and allyCount
 * (0021E918) are searched in both directions. On the way to the enemies one would expect enemyGroups (0021E7B8) and enemyCount
 * (0021E7AC); the caller uses the result as an index into enemyGroups. MsGetChrBtlPos (0021E764) does not write origin for
 * BTL_CHR_NONE either: it is still the last position read above. If the searched side has no group, minDistance and best are
 * never set. */
int TOBtlSearchRevNearTarget(void)
{
    s32 groups[20];
    float origin[3];
    float offset[3];
    float allyCenter[3];
    float enemyCenter[3];
    float direction[3];
    s32 firstChr;
    s16 best HOST_ONLY(= 0);
    s32 endChr;
    s32 groupCount;
    s32 nearCount;
    s32 i, j;
    float minDistance HOST_ONLY(= 0.0f);
    float bestScore HOST_ONLY(= 0.0f);

    memset(allyCenter, 0, sizeof(allyCenter));
    for (i = 0; i < toTarget.allyCount; i++) {
        for (j = 0; j < BTL_MON_TOP; j++) {
            if ((toTarget.allyGroups[i] >> j) & 1) {
                MsGetChrBtlPos(j, origin);
                allyCenter[0] += origin[0];
                allyCenter[1] = 0.0f;
                allyCenter[2] += origin[2];
            }
        }
    }
    allyCenter[0] /= (float)toTarget.allyCount;
    allyCenter[1] /= (float)toTarget.allyCount;
    allyCenter[2] /= (float)toTarget.allyCount;

    nearCount = 0;
    for (i = 0; i < toTarget.enemyCount; i++) {
        for (j = BTL_MON_TOP; j < BTL_MON_END; j++) {
            if ((toTarget.enemyGroups[i] >> j) & 1) {
                if (MsGetChrDist(j) == 0) {
                    nearCount++;
                }
            }
        }
    }

    memset(enemyCenter, 0, sizeof(enemyCenter));
    for (i = 0; i < toTarget.enemyCount; i++) {
        for (j = BTL_MON_TOP; j < BTL_MON_END; j++) {
            if ((toTarget.enemyGroups[i] >> j) & 1) {
                if (nearCount > 0 && MsGetChrDist(j) != 0) {
                    continue;
                }
                MsGetChrBtlPos(j, origin);
                enemyCenter[0] += origin[0];
                enemyCenter[1] = 0.0f;
                enemyCenter[2] += origin[2];
            }
        }
    }
    if (nearCount == 0) {
        nearCount = toTarget.enemyCount;
    }
    enemyCenter[0] /= (float)nearCount;
    enemyCenter[1] /= (float)nearCount;
    enemyCenter[2] /= (float)nearCount;

    MsGetChrBtlPos(toTarget.selectedId, origin);
    if (toTarget.selectedId < BTL_MON_TOP) {
        btlVecSub(direction, enemyCenter, allyCenter);
        firstChr = BTL_MON_TOP;
        endChr = BTL_MON_END;
        groupCount = toTarget.enemyCount;
        memcpy(groups, toTarget.enemyGroups, sizeof(toTarget.enemyGroups));
        for (i = 0; i < toTarget.enemyCount; i++) {
            for (j = BTL_MON_TOP; j < BTL_MON_END; j++) {
                if ((toTarget.enemyGroups[i] >> j) & 1) {
                    float distance;
                    btlOffsetToChr(j, origin, offset);
                    distance = (float)sqrt((double)btlVecDot(offset, offset));
                    if (i == 0) {
                        minDistance = distance;
                    } else if (distance < minDistance) {
                        minDistance = distance;
                    }
                }
            }
        }
    } else {
        btlVecSub(direction, allyCenter, enemyCenter);
        firstChr = 0;
        endChr = BTL_MON_TOP;
        groupCount = toTarget.allyCount;
        memcpy(groups, toTarget.allyGroups, sizeof(toTarget.allyGroups));
        for (i = 0; i < toTarget.allyCount; i++) {
            for (j = 0; j < BTL_MON_TOP; j++) {
                if ((toTarget.allyGroups[i] >> j) & 1) {
                    float distance;
                    btlOffsetToChr(j, origin, offset);
                    distance = (float)sqrt((double)btlVecDot(offset, offset));
                    if (i == 0) {
                        minDistance = distance;
                    } else if (distance < minDistance) {
                        minDistance = distance;
                    }
                }
            }
        }
    }

    if ((double)minDistance < 1.0) {
        minDistance = 1.0f;
    }

    for (i = 0; i < groupCount; i++) {
        for (j = firstChr; j < endChr; j++) {
            if ((groups[i] >> j) & 1) {
                float dot, directionLength, offsetLength, cosine, score;
                btlOffsetToChr(j, origin, offset);
                dot = btlVecDot(direction, offset);
                directionLength = (float)sqrt((double)btlVecDot(direction, direction));
                offsetLength = (float)sqrt((double)btlVecDot(offset, offset));
                /* With dot == 0 the angle is 90 degrees, but it counts as 0 here, the best there is. No data does this: the
                 * positions in the battle scenes of the disc never give 0 for a target that can be chosen. */
                if (directionLength == 0.0 || offsetLength == 0.0 || dot == 0.0) {
                    cosine = 1.0f;
                } else {
                    cosine = dot / (directionLength * offsetLength);
                }
                offsetLength /= minDistance;
                score = (float)(acos((double)cosine) * 180.0 / (double)3.1415927f) * offsetLength;
                if (i == 0) {
                    bestScore = score;
                    best = 0;
                } else if (score < bestScore) {
                    bestScore = score;
                    best = i;
                }
            }
        }
    }
    return best;
}


void TOBtlMemoryCursorPos(void)
{
    u16 commandId = g_TOBtlMenuWindowStack[1].commandId;
    int i, j;

    if (commandId == BTL_OPEN_RIGHT_WINDOW || commandId == BTL_OPEN_LEFT_WINDOW || commandId == BTL_COMMAND_SWITCH) {
        return;
    }
    for (i = 0; i <= g_BtlActionDepth; i++) {
        g_TOBtlCursorSaveTable[g_TOBtlActiveChrIdx][i].isTarget = g_TOBtlMenuWindowStack[i].isTarget;
        g_TOBtlCursorSaveTable[g_TOBtlActiveChrIdx][i].selectionCount = g_TOBtlMenuWindowStack[i].selectionCount;
        for (j = 0; j < g_TOBtlMenuWindowStack[i].selectionCount; j++) {
            g_TOBtlCursorSaveTable[g_TOBtlActiveChrIdx][i].selectedRows[j] = g_TOBtlMenuWindowStack[i].selectedRows[j];
            g_TOBtlCursorSaveTable[g_TOBtlActiveChrIdx][i].selectedItems[j] = g_TOBtlMenuWindowStack[i].selectedItems[j];
        }
        {
            BattleMenuWindow *window = &g_TOBtlMenuWindowStack[i];
            g_TOBtlCursorSaveTable[g_TOBtlActiveChrIdx][i].commandId = window->commandId;
            g_TOBtlCursorSaveTable[g_TOBtlActiveChrIdx][i].targetMask = window->targetMask;
            g_TOBtlCursorSaveTable[g_TOBtlActiveChrIdx][i].targetSide = window->targetSide;
            g_TOBtlCursorSaveTable[g_TOBtlActiveChrIdx][i].targetMode = window->targetMode;
            g_TOBtlCursorSaveTable[g_TOBtlActiveChrIdx][i].cursor = window->cursor;
            g_TOBtlCursorSaveTable[g_TOBtlActiveChrIdx][i].top = window->top;
        }
    }
    g_TOBtlCursorMemorySetFlags[g_TOBtlActiveChrIdx] = 1;
}

/* What the character on turn chose last time at the present depth of the menu */
#define SAVED_CURSOR g_TOBtlCursorSaveTable[g_TOBtlActiveChrIdx][g_BtlActionDepth]

void TOBtlSetDefaultCursorPos(BattleMenuWindow *window)
{
    BattleMenuWindow *windows = g_TOBtlMenuWindowStack;
    int found = 0;
    int i, j;

    if (windows[g_BtlActionDepth].commandId != SAVED_CURSOR.commandId) {
        return;
    }
    if (windows[g_BtlActionDepth].isTarget == 0) {
        for (i = 0; i < windows[g_BtlActionDepth].count; i++) {
            if (SAVED_CURSOR.selectedItems[windows[g_BtlActionDepth].selectionIndex] ==
                windows[g_BtlActionDepth].items[i]) {
                found = 1;
                break;
            }
        }
        if (found == 1) {
            g_TOBtlMenuWindowStack[g_BtlActionDepth].isTarget = SAVED_CURSOR.isTarget;
            g_TOBtlMenuWindowStack[g_BtlActionDepth].selectedRows[g_TOBtlMenuWindowStack[g_BtlActionDepth].selectionIndex] = i;
            /* Bug of the original: the last index is taken from window number i, but i is the place in the list; from place 8 on it is
             * read behind the eight windows. A wrong item stays only until the pad function stores the one under the cursor. */
            g_TOBtlMenuWindowStack[g_BtlActionDepth].selectedItems[g_TOBtlMenuWindowStack[g_BtlActionDepth].selectionIndex] = SAVED_CURSOR.selectedItems[g_TOBtlMenuWindowStack[i].selectionIndex];
            g_TOBtlMenuWindowStack[g_BtlActionDepth].commandId = SAVED_CURSOR.commandId;
            {
                BattleMenuWindow *cur = &g_TOBtlMenuWindowStack[g_BtlActionDepth];
                cur->top = (i / cur->cols) * cur->cols - cur->cols;
                if (cur->count < cur->cols * cur->rows) {
                    cur->top = 0;
                } else {
                    if (i < cur->cols) {
                        cur->top = 0;
                    }
                    if (i > ((cur->count + cur->cols - 1) / cur->cols) * cur->cols - cur->cols - 1) {
                        cur->top = ((cur->count + cur->cols - 1) / cur->cols) * cur->cols - cur->cols * cur->rows;
                    }
                }
            }
            {
                BattleMenuWindow *cur = &g_TOBtlMenuWindowStack[g_BtlActionDepth];
                cur->cursor = i;
                cur->targetMask = SAVED_CURSOR.targetMask;
            }
        } else {
            g_TOBtlMenuWindowStack[g_BtlActionDepth].cursor = 0;
            g_TOBtlMenuWindowStack[g_BtlActionDepth].top = 0;
        }
    }
    if (g_TOBtlMenuWindowStack[g_BtlActionDepth].isTarget == 1) {
        if (SAVED_CURSOR.targetMask != 0) {
            switch (SAVED_CURSOR.targetMode) {
            case TARGET_MODE_SINGLE:
                if (SAVED_CURSOR.targetSide == TARGET_SIDE_ALLIES) {
                    for (i = 0; i < BTL_MON_TOP; i++) {
                        if (toTarget.allyGroups[i] == SAVED_CURSOR.targetMask) {
                            toTarget.selectedMask = toTarget.allyGroups[i];
                            toTarget.cursor = i;
                            toTarget.side = TARGET_SIDE_ALLIES;
                            for (j = 0; j < BTL_MON_TOP; j++) {
                                if ((toTarget.selectedMask >> j) & 1) {
                                    toTarget.selectedId = j;
                                }
                            }
                            toTarget.groupCount = toTarget.allyCount;
                            toTarget.activeGroups = toTarget.allyGroups;
                            break;
                        }
                    }
                } else {
                    for (i = 0; i < 8; i++) {
                        if (toTarget.enemyGroups[i] == SAVED_CURSOR.targetMask) {
                            toTarget.selectedMask = toTarget.enemyGroups[i];
                            toTarget.side = TARGET_SIDE_ENEMIES;
                            toTarget.cursor = i;
                            for (j = BTL_MON_TOP; j < BTL_MON_END; j++) {
                                if ((toTarget.selectedMask >> j) & 1) {
                                    toTarget.selectedId = j;
                                }
                            }
                            toTarget.groupCount = toTarget.enemyCount;
                            toTarget.activeGroups = toTarget.enemyGroups;
                            break;
                        }
                    }
                }
                break;
            case TARGET_MODE_SIDE:
                if (SAVED_CURSOR.targetSide == TARGET_SIDE_ALLIES) {
                    toTarget.selectedMask = toTarget.allyGroups[0];
                    toTarget.groupCount = toTarget.allyCount;
                    toTarget.selectedId = BTL_CHR_NONE;
                    toTarget.activeGroups = toTarget.allyGroups;
                    toTarget.cursor = 0;
                    toTarget.side = TARGET_SIDE_ALLIES;
                } else {
                    s32 enemies = toTarget.enemyGroups[0];
                    toTarget.side = TARGET_SIDE_ENEMIES;
                    toTarget.groupCount = toTarget.enemyCount;
                    toTarget.selectedMask = enemies;
                    toTarget.selectedId = BTL_CHR_NONE;
                    toTarget.activeGroups = toTarget.enemyGroups;
                    toTarget.cursor = 0;
                }
                break;
            case TARGET_MODE_GROUP:
                if (SAVED_CURSOR.targetSide == TARGET_SIDE_ALLIES) {
                    for (i = 0; i < toTarget.allyCount; i++) {
                        if (SAVED_CURSOR.targetMask & toTarget.allyGroups[i]) {
                            toTarget.cursor = i;
                            toTarget.groupCount = toTarget.allyCount;
                            toTarget.selectedMask = toTarget.allyGroups[i];
                            toTarget.selectedId = BTL_CHR_NONE;
                            toTarget.activeGroups = toTarget.allyGroups;
                            toTarget.side = TARGET_SIDE_ALLIES;
                            break;
                        }
                    }
                } else {
                    for (i = 0; i < toTarget.enemyCount; i++) {
                        if (SAVED_CURSOR.targetMask & toTarget.enemyGroups[i]) {
                            toTarget.side = TARGET_SIDE_ENEMIES;
                            toTarget.cursor = i;
                            toTarget.selectedMask = toTarget.enemyGroups[i];
                            toTarget.selectedId = BTL_CHR_NONE;
                            toTarget.activeGroups = toTarget.enemyGroups;
                            toTarget.groupCount = toTarget.enemyCount;
                            break;
                        }
                    }
                }
                break;
            }
        }
    }
}

void TOBtlResetCursorQueue(void)
{
    g_TOBtlCursorQueueCount = 0;
    memset(g_TOBtlCursorQueue, 0, CURSOR_QUEUE_SIZE * sizeof(TOBtlCursor));
}

void TOBtlDrawCursorQueue(void)
{
    int i;

    for (i = 0; i < g_TOBtlCursorQueueCount; i++) {
        TOMakePktShapeCursor(g_TOBtlCursorQueue[i].kind, g_TOBtlCursorQueue[i].x, g_TOBtlCursorQueue[i].y);
    }
    g_TOBtlCursorQueueCount = 0;
}

void TOBtlAddCursorQueue(int kind, s16 x, s16 y)
{
    if (g_TOBtlCursorQueueCount < CURSOR_QUEUE_SIZE) {
        g_TOBtlCursorQueue[g_TOBtlCursorQueueCount].kind = kind;
        g_TOBtlCursorQueue[g_TOBtlCursorQueueCount].x = x;
        g_TOBtlCursorQueue[g_TOBtlCursorQueueCount].y = y;
        g_TOBtlCursorQueueCount++;
    }
}

void TOBtlDrawDamageValue2(void)
{
    int sp;
    int i;

    memset(&sp, 0, 4);
    TOMkpSetEnvSubFont();
    for (i = 0; i < g_TOBtlDamageGlyphCount; i++) {
        BattleDamageGlyph *glyphs = g_TOBtlDamageGlyphs;
        BattleDamageGlyph *glyph = &glyphs[i];

        if (glyph->code >= 0 && glyph->code < 10) {
            TOMakePktBtlDamageNumRGBA(glyph->code, glyph->x, glyph->y, glyph->color.c[0], glyph->color.c[1], glyph->color.c[2], glyph->color.c[3]);
        } else if (glyph->code == DAMAGE_GLYPH_OVERKILL) {
            TOMakePktBtlIconA(BTL_ICON_OVERKILL, glyph->x, glyph->y, glyph->color.c[3]);
        } else if (glyph->code == DAMAGE_GLYPH_BLOCKED) {
            TOMakePktBtlIconA(BTL_ICON_BLOCKED, glyph->x, glyph->y, glyph->color.c[3]);
        } else if (glyph->code == DAMAGE_GLYPH_MISSED) {
            TOMakePktBtlIconA(BTL_ICON_MISSED, glyph->x, glyph->y, glyph->color.c[3]);
        } else if (glyph->code == DAMAGE_GLYPH_MP) {
            TOMakePktBtlIconA(BTL_ICON_MP, glyph->x, glyph->y, glyph->color.c[3]);
        }
    }
    g_TOBtlDamageGlyphCount = 0;
}

void TOBtlDrawChangeSeqAnm0(int chr, int x, int y)
{
    TOMakePktSampleBlueWindowXY2(x, y, x + 0xA2, y + 0x2C);
    TOMkpShapeXY(MENU_SHAPE_FACE_0 + chr, x + 2, y + 2);
    TOMkpEasyMesFontLCenter(TOBtlGetChrName(chr), x + 0x61, y + 2);
    TOBtlDrawParamPlate(chr, x + 2, y + 0x17);
}


void TOBtlDrawParamPlate(int chr, int x, int y)
{
    s16 plateRect[4];
    u8 color[4];
    s16 hpIconPos[2];
    s16 hpValuePos[2];
    s16 mpIconPos[2];
    s16 mpValuePos[2];
    s16 gaugeFrameRect[4];
    s16 gaugeFillRect[4];

    plateRect[0] = x;
    plateRect[1] = y;
    plateRect[2] = g_TOBtlParamPlateW;
    plateRect[3] = g_TOBtlParamPlateH;
    color[0] = g_TOBtlParamPlateColorR;
    color[1] = g_TOBtlParamPlateColorG;
    color[2] = g_TOBtlParamPlateColorB;
    color[3] = g_TOBtlParamPlateColorA;
    hpIconPos[0] = g_TOBtlParamPlateHpIconOfsX + x;
    hpIconPos[1] = g_TOBtlParamPlateHpIconOfsY + y;
    hpValuePos[0] = g_TOBtlParamPlateHpValueOfsX + x;
    hpValuePos[1] = g_TOBtlParamPlateHpValueOfsY + y;
    mpIconPos[0] = g_TOBtlParamPlateMpIconOfsX + x;
    mpIconPos[1] = g_TOBtlParamPlateMpIconOfsY + y;
    mpValuePos[0] = g_TOBtlParamPlateMpValueOfsX + x;
    mpValuePos[1] = g_TOBtlParamPlateMpValueOfsY + y;
    gaugeFrameRect[0] = g_TOBtlGaugeFrameX + x;
    gaugeFrameRect[1] = g_TOBtlGaugeFrameY + y;
    gaugeFrameRect[2] = g_TOBtlGaugeFrameW;
    gaugeFrameRect[3] = g_TOBtlGaugeFrameH;
    gaugeFillRect[0] = g_TOBtlGaugeFillOfsX + gaugeFrameRect[0];
    gaugeFillRect[1] = g_TOBtlGaugeFillOfsY + gaugeFrameRect[1];
    gaugeFillRect[2] = g_TOBtlGaugeFillW;
    gaugeFillRect[3] = g_TOBtlGaugeFillH;

    TOMakePktBoxXYWHRGBA(plateRect[0], plateRect[1], plateRect[2], plateRect[3], color[0], color[1], color[2], color[3]);
    TOMkpShapeXY(MENU_SHAPE_A2(MENU_SHAPE_HP), hpIconPos[0], hpIconPos[1]);
    TOMkpValueFontMClutRight(TOBtlGetChrHP(chr), hpValuePos[0], hpValuePos[1], TOBtlGetChrParamFontColor(TOBtlGetChrHP(chr), TOBtlGetChrHPmax(chr)));
    TOMkpShapeXY(MENU_SHAPE_A2(MENU_SHAPE_MP), mpIconPos[0], mpIconPos[1]);
    TOMkpValueFontMClutRight(TOBtlGetChrMP(chr), mpValuePos[0], mpValuePos[1], 0);
    TOBtlDrawLimitGauge(chr, gaugeFrameRect[0], gaugeFrameRect[1]);
}

s32 TOBtlGetChrHP(int chr)
{
    return MsGetRamChrHP(chr);
}

s32 TOBtlGetChrMP(int chr)
{
    return MsGetRamChrMP(chr);
}

s32 TOBtlGetChrHPmax(int chr)
{
    return MsGetRamChrHPmax(chr);
}

s32 TOBtlGetChrMPmax(int chr)
{
    return MsGetRamChrMPmax(chr);
}

u8 *TOBtlGetChrName(int chr)
{
    return TOGetSaveChrName(chr);
}

/* MsCalcWeakLevel: 1 below a half, 2 below a quarter, 3 no HP */
s32 TOBtlGetChrParamFontColor(int hp, int maxHp)
{
    switch (MsCalcWeakLevel(hp, maxHp)) {
    case 0:
        return 0;
    case 1:
    case 2:
        return 2;
    case 3:
        return 0x53;
    default:
        return 0;
    }
}
