/* Original in-game debug menus, built-in MsDebug/g_BtlDebug cheats, and Blitzball cheats.
 *
 * All actions execute on the game thread inside ffxDebugMenusTick() (called from
 * sceGsSwapDBuffDc at the end of a frame), so opening menus, jumping to debug events,
 * or applying party/battle/Blitzball modifications is completely thread-safe. */
#include "ffx_debug_menus.h"
#include "ffx_features.h"
#include "platform.h"
#include "game_libc.h"
#include "ffx/globals.h"
#include "ffx/chr_cmd.h"
#include "ffx/atel_actor_table.h"
#include "ffx/menu_screens.h"
#include "game_libc_end.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Game functions & globals */
int CDfileSize_CD_EX(int group, int file);
void AtelSetEventJumpNoFade(int event, int entry);
int Sg_MenuSetReserve(s32 a);
s8 MsBattleGetStatus(void);
void MsDebugFullMember(void);
void MsDebugFullStats(void);
void MsDebugFullSummon(void);
void MsDebugFullCommand(void);
void MsDebugFullItem(void);
void MsDebugSetAllSP(void);
void MsDebugFullGill(void);
void MsDebugWeakMonsters(int flag);
void MsDebugWeakParty(int flag);
void MsDebugAbilityOne(void);
void MsSetSavePartyMember(int, int, int);
void MsGetSavePartyMember(int *, int *, int *);
void TkMsImportantSet(int a);
int TkGetNowEventJumpId(void);

extern s8 g_TODebugPrintFlag;
extern s8 g_BtlDebugNoDamageParty;
extern s8 g_BtlDebugFreeMp;
extern s8 g_BtlDebugNoCost;
extern s8 g_BtlDebugAlwaysHit;
extern s8 g_BtlDebugAlwaysCrit;
extern s8 g_BtlDebugDamage10000;
extern s8 g_BtlDebugDamage100000;
extern s8 g_BtlDebugRareSteal;
extern s8 g_BtlDebugApX100;
extern s8 g_BtlDebugGilX100;
extern u8 g_BtlFirstAttackSet;

FfxDebugFlags ffxDebugFlags;

static volatile int s_PendingAction = FFX_DBG_NONE;
static int s_FlagsDirty;
static int s_AppliedAnyFlag;
static int s_CliPending = FFX_DBG_NONE;
static int s_CustomEventId = -1;

enum { GROUP_EVENTS = 12 };

static int eventPresent(int eventId)
{
    int total;

    if (!g_CdSys.groupOffsets || eventId < 0) {
        return 0;
    }
    total = g_CdSys.groupOffsets[GROUP_EVENTS + 1] - g_CdSys.groupOffsets[GROUP_EVENTS];
    return eventId * 18 < total && CDfileSize_CD_EX(GROUP_EVENTS, eventId * 18) > 0;
}

static void showToast(const char *text)
{
    snprintf(ffxHudToastText, sizeof(ffxHudToastText), "%s", text);
    ffxHudToastTicks = 180;
}

void ffxDebugRequest(FfxDebugAction action)
{
    if (action > FFX_DBG_NONE && action < FFX_DBG_ACTION_COUNT) {
        s_PendingAction = (int)action;
    }
}

FfxDebugAction ffxDebugParseName(const char *name)
{
    if (!name || !*name) {
        return FFX_DBG_NONE;
    }
    if (!strcmp(name, "dev") || !strcmp(name, "event1") || !strcmp(name, "debug")) {
        return FFX_DBG_EVENT_DEV_MENU;
    }
    if (!strcmp(name, "boot") || !strcmp(name, "event0")) {
        return FFX_DBG_EVENT_BOOT_ROOM;
    }
    if (!strcmp(name, "blitz") || !strcmp(name, "blitzball") || !strcmp(name, "event347")) {
        return FFX_DBG_EVENT_BLITZ_STADIUM;
    }
    if (!strcmp(name, "blitz-tuto") || !strcmp(name, "event355")) {
        return FFX_DBG_EVENT_BLITZ_TUTORIAL;
    }
    if (!strcmp(name, "airship") || !strcmp(name, "event322")) {
        return FFX_DBG_EVENT_AIRSHIP_BRIDGE;
    }
    if (!strcmp(name, "newgame") || !strcmp(name, "event23")) {
        return FFX_DBG_EVENT_NEW_GAME;
    }
    if (!strcmp(name, "sample") || !strcmp(name, "event2")) {
        return FFX_DBG_EVENT_SAMPLE;
    }
    if (!strcmp(name, "sample2") || !strcmp(name, "event3")) {
        return FFX_DBG_EVENT_SAMPLE2;
    }
    if (!strcmp(name, "sasaoka-ev") || !strcmp(name, "event4")) {
        return FFX_DBG_EVENT_SASAOKA_EV;
    }
    if (!strcmp(name, "katano") || !strcmp(name, "event5")) {
        return FFX_DBG_EVENT_KATANO;
    }
    if (!strcmp(name, "camera") || !strcmp(name, "event6")) {
        return FFX_DBG_EVENT_CAMERA;
    }
    if (!strcmp(name, "sugimoto") || !strcmp(name, "event7")) {
        return FFX_DBG_EVENT_SUGIMOTO;
    }
    if (!strcmp(name, "event8")) {
        return FFX_DBG_EVENT_DEBUG8;
    }
    if (!strcmp(name, "sound") || !strcmp(name, "event9")) {
        return FFX_DBG_EVENT_SOUND;
    }
    if (!strcmp(name, "yanagimachi") || !strcmp(name, "event10")) {
        return FFX_DBG_EVENT_YANAGIMACHI;
    }
    if (!strcmp(name, "sasaoka") || !strcmp(name, "event11")) {
        return FFX_DBG_EVENT_SASAOKA;
    }
    if (!strcmp(name, "event12")) {
        return FFX_DBG_EVENT_DEBUG12;
    }
    if (!strcmp(name, "minekawa") || !strcmp(name, "event13")) {
        return FFX_DBG_EVENT_MINEKAWA;
    }
    if (!strcmp(name, "menu-test") || !strcmp(name, "event14")) {
        return FFX_DBG_EVENT_MENU_TEST;
    }
    if (!strcmp(name, "ishii") || !strcmp(name, "event15")) {
        return FFX_DBG_EVENT_ISHII;
    }
    if (!strcmp(name, "nakazawa") || !strcmp(name, "event25")) {
        return FFX_DBG_EVENT_NAKAZAWA;
    }
    if (!strcmp(name, "monster") || !strcmp(name, "sphere") || !strcmp(name, "event378")) {
        return FFX_DBG_EVENT_MONSTER_SPHERE;
    }
    if (!strcmp(name, "save")) {
        return FFX_DBG_MENU_SAVE;
    }
    if (!strcmp(name, "load")) {
        return FFX_DBG_MENU_LOAD;
    }
    if (!strcmp(name, "item-shop")) {
        return FFX_DBG_MENU_ITEM_SHOP;
    }
    if (!strcmp(name, "weapon-shop")) {
        return FFX_DBG_MENU_WEAPON_SHOP;
    }
    if (!strcmp(name, "name-entry")) {
        return FFX_DBG_MENU_NAME_ENTRY;
    }
    if (!strcmp(name, "full-party")) {
        return FFX_DBG_CMD_FULL_PARTY;
    }
    if (!strcmp(name, "full-stats")) {
        return FFX_DBG_CMD_FULL_STATS;
    }
    if (!strcmp(name, "full-commands")) {
        return FFX_DBG_CMD_FULL_COMMANDS;
    }
    if (!strcmp(name, "full-items")) {
        return FFX_DBG_CMD_FULL_ITEMS;
    }
    if (!strcmp(name, "max-gil")) {
        return FFX_DBG_CMD_MAX_GIL_SP;
    }
    if (!strcmp(name, "all-albhed")) {
        return FFX_DBG_CMD_ALL_ALBHED;
    }
    if (!strcmp(name, "overdrive-modes")) {
        return FFX_DBG_CMD_OVERDRIVE_MODES;
    }
    if (!strcmp(name, "weak-monsters")) {
        return FFX_DBG_CMD_WEAK_MONSTERS;
    }
    if (!strcmp(name, "heal-party")) {
        return FFX_DBG_CMD_HEAL_PARTY;
    }
    if (!strcmp(name, "blitz-max")) {
        return FFX_DBG_BLITZ_MAX_TEAM;
    }
    if (!strcmp(name, "blitz-techs")) {
        return FFX_DBG_BLITZ_ALL_TECHS;
    }
    if (!strcmp(name, "blitz-dump")) {
        return FFX_DBG_BLITZ_DUMP_STATE;
    }
    if (!strncmp(name, "event:", 6) && name[6] >= '0' && name[6] <= '9') {
        s_CustomEventId = (int)strtol(name + 6, 0, 10);
        return FFX_DBG_EVENT_CUSTOM;
    }
    return FFX_DBG_NONE;
}

unsigned int ffxDebugDiscMask(void)
{
    static const struct { int eventId; unsigned int bit; } table[] = {
        { 0,   FFX_DBG_DISC_EVENT_0 },
        { 1,   FFX_DBG_DISC_EVENT_1 },
        { 2,   FFX_DBG_DISC_EVENT_2 },
        { 3,   FFX_DBG_DISC_EVENT_3 },
        { 4,   FFX_DBG_DISC_EVENT_4 },
        { 5,   FFX_DBG_DISC_EVENT_5 },
        { 6,   FFX_DBG_DISC_EVENT_6 },
        { 7,   FFX_DBG_DISC_EVENT_7 },
        { 8,   FFX_DBG_DISC_EVENT_8 },
        { 9,   FFX_DBG_DISC_EVENT_9 },
        { 10,  FFX_DBG_DISC_EVENT_10 },
        { 11,  FFX_DBG_DISC_EVENT_11 },
        { 12,  FFX_DBG_DISC_EVENT_12 },
        { 13,  FFX_DBG_DISC_EVENT_13 },
        { 14,  FFX_DBG_DISC_EVENT_14 },
        { 15,  FFX_DBG_DISC_EVENT_15 },
        { 25,  FFX_DBG_DISC_EVENT_25 },
        { 347, FFX_DBG_DISC_EVENT_347 },
        { 355, FFX_DBG_DISC_EVENT_355 },
        { 378, FFX_DBG_DISC_EVENT_378 },
    };
    unsigned int mask = 0;
    size_t i;

    for (i = 0; i < sizeof(table) / sizeof(*table); i++) {
        if (eventPresent(table[i].eventId)) {
            mask |= table[i].bit;
        }
    }
    return mask;
}

/* ---- Blitzball save data cheats (SaveData.x11EC[0x1000]) ----
 *
 * Offsets verified directly against PAL event:347 live memory dump (relative to g_SaveData.x11EC):
 *   0x0000 .. 0x00EF : Learned techs low  (60 x u32 LE, techs 0..31)
 *   0x00F0 .. 0x01DF : Learned techs high (60 x u32 LE, techs 32..59)
 *   0x03CE .. 0x0409 : Player levels      (60 x u8, 1..99; Tidus=0, Wakka=1, Datto=2..Keepa=6)
 *   0x041A .. 0x0449 : Team rosters       (6 teams x 8 u8 player IDs; Team 5 = Besaid Aurochs @ 0x0442)
 *   0x052A .. 0x0565 : Contract games     (60 x u8; 0xFF = infinite for Tidus/Wakka)
 *   0x0568 .. 0x05DF : Player EXP         (60 x u16 LE) */
enum {
    BLITZ_PLAYERS      = 60,
    BLITZ_OFS_TECHS_LO = 0x0000,
    BLITZ_OFS_TECHS_HI = 0x00F0,
    BLITZ_OFS_LEVELS   = 0x03CE,
    BLITZ_OFS_AUROCHS  = 0x0442,
    BLITZ_OFS_CONTRACT = 0x052A,
    BLITZ_OFS_EXP      = 0x0568
};

static void blitzDumpState(void)
{
    const u8 *base = (const u8 *)&g_SaveData;
    int i, j;

    ffxLog("debug: blitz dump (SaveData + 0x01EC..0x21EC, non-zero 16-byte rows):");
    for (i = 0x01EC; i < 0x21EC; i += 16) {
        int nonzero = 0;
        for (j = 0; j < 16; j++) {
            if (base[i + j] != 0) {
                nonzero = 1;
                break;
            }
        }
        if (nonzero) {
            ffxLog("  sd+%04x: %02x %02x %02x %02x %02x %02x %02x %02x  %02x %02x %02x %02x %02x %02x %02x %02x",
                   i,
                   base[i + 0], base[i + 1], base[i + 2], base[i + 3], base[i + 4], base[i + 5], base[i + 6], base[i + 7],
                   base[i + 8], base[i + 9], base[i + 10], base[i + 11], base[i + 12], base[i + 13], base[i + 14], base[i + 15]);
        }
    }
}

static void blitzUnlockAllTechs(int quiet)
{
    u8 *bb = g_SaveData.x11EC;
    int i;

    for (i = 0; i < BLITZ_PLAYERS; i++) {
        u32 lo = 0xFFFFFFFFu;
        u32 hi = 0x0FFFFFFFu; /* 60 techniques (bits 0..59) */
        memcpy(bb + BLITZ_OFS_TECHS_LO + i * 4, &lo, 4);
        memcpy(bb + BLITZ_OFS_TECHS_HI + i * 4, &hi, 4);
    }
    if (!quiet) {
        ffxLog("debug: blitzball unlocked all 60 techniques for all %d players", BLITZ_PLAYERS);
        showToast("BLITZ: ALL TECHS UNLOCKED");
    }
}

static void blitzMaxAurochs(int quiet)
{
    u8 *bb = g_SaveData.x11EC;
    int i;
    /* Unlock all techs + set Besaid Aurochs roster players (plus Tidus/Wakka/Datto/Letty/Jassu/Botta/Keepa)
     * to Lv 99, max EXP, and 99-game contracts. */
    blitzUnlockAllTechs(1);
    for (i = 0; i < 8; i++) {
        u8 pid = bb[BLITZ_OFS_AUROCHS + i];
        if (pid < BLITZ_PLAYERS) {
            u16 exp = 9999;
            bb[BLITZ_OFS_LEVELS + pid] = 99;
            if (bb[BLITZ_OFS_CONTRACT + pid] != 0xFF) {
                bb[BLITZ_OFS_CONTRACT + pid] = 99;
            }
            memcpy(bb + BLITZ_OFS_EXP + pid * 2, &exp, 2);
        }
    }
    /* Always boost the 7 default Aurochs (0..6: Tidus, Wakka, Datto, Letty, Jassu, Botta, Keepa) */
    for (i = 0; i < 7; i++) {
        u16 exp = 9999;
        bb[BLITZ_OFS_LEVELS + i] = 99;
        if (bb[BLITZ_OFS_CONTRACT + i] != 0xFF) {
            bb[BLITZ_OFS_CONTRACT + i] = 99;
        }
        memcpy(bb + BLITZ_OFS_EXP + i * 2, &exp, 2);
    }
    if (!quiet) {
        ffxLog("debug: blitzball maxed Aurochs (Lv 99, 99 contracts, all techs)");
        showToast("BLITZ: AUROCHS MAXED");
    }
}

static void jumpEvent(int eventId, const char *label)
{
    if (!eventPresent(eventId)) {
        char msg[64];
        ffxLog("debug: event %d (%s) is not present on this disc", eventId, label);
        snprintf(msg, sizeof(msg), "NOT ON DISC (EVENT %d)", eventId);
        showToast(msg);
        return;
    }
    if (MsBattleGetStatus() != 0) {
        ffxLog("debug: cannot jump to event %d (%s) during battle", eventId, label);
        showToast("EXIT BATTLE FIRST");
        return;
    }
    ffxLog("debug: jumping to event %d (%s)", eventId, label);
    AtelSetEventJumpNoFade(eventId, 0);
    showToast(label);
}

static void openSystemMenu(s32 mode, const char *label)
{
    if (MsBattleGetStatus() != 0) {
        ffxLog("debug: cannot open %s during battle", label);
        showToast("EXIT BATTLE FIRST");
        return;
    }
    ffxLog("debug: opening menu 0x%X (%s)", (unsigned)mode, label);
    Sg_MenuSetReserve(mode);
}

static void executeAction(FfxDebugAction action)
{
    int i, a, b, c;

    switch (action) {
    case FFX_DBG_EVENT_DEV_MENU:
        jumpEvent(1, "DEV DEBUG MENU");
        break;
    case FFX_DBG_EVENT_BOOT_ROOM:
        jumpEvent(0, "DEBUG BOOT ROOM");
        break;
    case FFX_DBG_EVENT_BLITZ_STADIUM:
        jumpEvent(347, "BLITZBALL STADIUM");
        break;
    case FFX_DBG_EVENT_BLITZ_TUTORIAL:
        jumpEvent(355, "BLITZBALL TUTORIAL");
        break;
    case FFX_DBG_EVENT_AIRSHIP_BRIDGE:
        jumpEvent(322, "AIRSHIP BRIDGE");
        break;
    case FFX_DBG_EVENT_NEW_GAME:
        jumpEvent(23, "NEW GAME / GRID");
        break;
    case FFX_DBG_EVENT_SAMPLE:
        jumpEvent(2, "SAMPLE DEBUG");
        break;
    case FFX_DBG_EVENT_SAMPLE2:
        jumpEvent(3, "SAMPLE 2 DEBUG");
        break;
    case FFX_DBG_EVENT_SASAOKA_EV:
        jumpEvent(4, "SASAOKA EVENT DEBUG");
        break;
    case FFX_DBG_EVENT_KATANO:
        jumpEvent(5, "KATANO DEBUG");
        break;
    case FFX_DBG_EVENT_CAMERA:
        jumpEvent(6, "CAMERA DEBUG");
        break;
    case FFX_DBG_EVENT_SUGIMOTO:
        jumpEvent(7, "SUGIMOTO DEBUG");
        break;
    case FFX_DBG_EVENT_DEBUG8:
        jumpEvent(8, "DEBUG EVENT 8");
        break;
    case FFX_DBG_EVENT_SOUND:
        jumpEvent(9, "SOUND DEBUG");
        break;
    case FFX_DBG_EVENT_YANAGIMACHI:
        jumpEvent(10, "YANAGIMACHI DEBUG");
        break;
    case FFX_DBG_EVENT_SASAOKA:
        jumpEvent(11, "SASAOKA DEBUG");
        break;
    case FFX_DBG_EVENT_DEBUG12:
        jumpEvent(12, "DEBUG EVENT 12");
        break;
    case FFX_DBG_EVENT_MINEKAWA:
        jumpEvent(13, "MINEKAWA DEBUG");
        break;
    case FFX_DBG_EVENT_MENU_TEST:
        jumpEvent(14, "MENU DEBUG");
        break;
    case FFX_DBG_EVENT_ISHII:
        jumpEvent(15, "ISHII DEBUG");
        break;
    case FFX_DBG_EVENT_NAKAZAWA:
        jumpEvent(25, "NAKAZAWA TEST");
        break;
    case FFX_DBG_EVENT_MONSTER_SPHERE:
        jumpEvent(378, "MONSTER/SPHERE TEST");
        break;
    case FFX_DBG_EVENT_CUSTOM:
        if (s_CustomEventId >= 0) {
            char label[32];
            snprintf(label, sizeof(label), "EVENT %d", s_CustomEventId);
            jumpEvent(s_CustomEventId, label);
        }
        break;
    case FFX_DBG_MENU_SAVE:
        openSystemMenu(TK_MENU_MODE_SAVE, "SAVE MENU");
        break;
    case FFX_DBG_MENU_LOAD:
        openSystemMenu(TK_MENU_MODE_LOAD, "LOAD MENU");
        break;
    case FFX_DBG_MENU_ITEM_SHOP:
        openSystemMenu(TK_MENU_MODE_ITEM_SHOP, "ITEM SHOP");
        break;
    case FFX_DBG_MENU_WEAPON_SHOP:
        openSystemMenu(TK_MENU_MODE_WEAPON_SHOP, "WEAPON SHOP");
        break;
    case FFX_DBG_MENU_NAME_ENTRY:
        openSystemMenu(TK_MENU_MODE_NAME_ENTRY, "NAME ENTRY");
        break;
    case FFX_DBG_CMD_FULL_PARTY:
        MsDebugFullMember();
        MsDebugFullSummon();
        MsGetSavePartyMember(&a, &b, &c);
        if (a == 0xFF || b == 0xFF || c == 0xFF) {
            MsSetSavePartyMember(0, 1, 2);
        }
        ffxLog("debug: MsDebugFullMember + MsDebugFullSummon");
        showToast("FULL PARTY & AEONS");
        break;
    case FFX_DBG_CMD_FULL_STATS:
        MsDebugFullStats();
        ffxLog("debug: MsDebugFullStats");
        showToast("MAX STATS (99999/255)");
        break;
    case FFX_DBG_CMD_FULL_COMMANDS:
        MsDebugFullCommand();
        ffxLog("debug: MsDebugFullCommand");
        showToast("ALL COMMANDS UNLOCKED");
        break;
    case FFX_DBG_CMD_FULL_ITEMS:
        MsDebugFullItem();
        ffxLog("debug: MsDebugFullItem");
        showToast("ALL ITEMS x99");
        break;
    case FFX_DBG_CMD_MAX_GIL_SP:
        MsDebugFullGill();
        MsDebugSetAllSP();
        ffxLog("debug: MsDebugFullGill + MsDebugSetAllSP");
        showToast("MAX GIL & 98 S.LV");
        break;
    case FFX_DBG_CMD_ALL_ALBHED:
        for (i = 0; i < 26; i++) {
            TkMsImportantSet(0xA004 + i);
        }
        ffxLog("debug: unlocked all 26 Al Bhed primers");
        showToast("ALL 26 AL BHED PRIMERS");
        break;
    case FFX_DBG_CMD_OVERDRIVE_MODES:
        MsDebugAbilityOne();
        ffxLog("debug: MsDebugAbilityOne");
        showToast("OVERDRIVE MODES: 1 USE");
        break;
    case FFX_DBG_CMD_WEAK_MONSTERS:
        if (MsBattleGetStatus() != 1) {
            showToast("ONLY IN BATTLE");
        } else {
            MsDebugWeakMonsters(1);
            ffxLog("debug: MsDebugWeakMonsters(1)");
            showToast("ENEMIES SET TO 1 HP");
        }
        break;
    case FFX_DBG_CMD_HEAL_PARTY:
        if (MsBattleGetStatus() != 1) {
            showToast("ONLY IN BATTLE");
        } else {
            MsDebugWeakParty(0);
            ffxLog("debug: MsDebugWeakParty(0)");
            showToast("PARTY FULL HEALED");
        }
        break;
    case FFX_DBG_BLITZ_MAX_TEAM:
        blitzMaxAurochs(0);
        break;
    case FFX_DBG_BLITZ_ALL_TECHS:
        blitzUnlockAllTechs(0);
        break;
    case FFX_DBG_BLITZ_DUMP_STATE:
        blitzDumpState();
        break;
    default:
        break;
    }
}

static void syncBattleDebugFlags(void)
{
    int any = ffxDebugFlags.engineDebug || ffxDebugFlags.effectDebug || ffxDebugFlags.menuDebugHud ||
              ffxDebugFlags.invincible || ffxDebugFlags.freeMp || ffxDebugFlags.alwaysCrit ||
              ffxDebugFlags.fixedDamage || ffxDebugFlags.apGil100x || ffxDebugFlags.rareSteal ||
              ffxDebugFlags.firstStrike;

    if (!any && !s_AppliedAnyFlag && !s_FlagsDirty) {
        return;
    }
    s_AppliedAnyFlag = any;
    s_FlagsDirty = 0;
    ffx_debugmode           = (s8)(ffxDebugFlags.engineDebug ? 1 : 0);
    g_OpDebugMode           = (s8)(ffxDebugFlags.effectDebug ? 1 : 0);
    g_TODebugPrintFlag      = (s8)(ffxDebugFlags.menuDebugHud ? 1 : 0);
    g_BtlDebugNoDamageParty = (s8)(ffxDebugFlags.invincible ? 1 : 0);
    g_BtlDebugFreeMp        = (s8)(ffxDebugFlags.freeMp ? 1 : 0);
    g_BtlDebugNoCost        = (s8)(ffxDebugFlags.freeMp ? 1 : 0);
    g_BtlDebugAlwaysHit     = (s8)(ffxDebugFlags.alwaysCrit ? 1 : 0);
    g_BtlDebugAlwaysCrit    = (s8)(ffxDebugFlags.alwaysCrit ? 1 : 0);
    g_BtlDebugDamage10000   = (s8)(ffxDebugFlags.fixedDamage == 1 ? 1 : 0);
    g_BtlDebugDamage100000  = (s8)(ffxDebugFlags.fixedDamage == 2 ? 1 : 0);
    g_BtlDebugApX100        = (s8)(ffxDebugFlags.apGil100x ? 1 : 0);
    g_BtlDebugGilX100       = (s8)(ffxDebugFlags.apGil100x ? 1 : 0);
    g_BtlDebugRareSteal     = (s8)(ffxDebugFlags.rareSteal ? 1 : 0);
    g_BtlFirstAttackSet     = (u8)(ffxDebugFlags.firstStrike ? 1 : 0);
}

void ffxDebugMenusTick(void)
{
    int action;

    /* One-shot CLI --debug-menu trigger once the game reaches an active field */
    if (ffxOptions.debugMenu && !s_CliPending) {
        s_CliPending = (int)ffxDebugParseName(ffxOptions.debugMenu);
        if (s_CliPending == FFX_DBG_NONE) {
            ffxFatal("unknown --debug-menu '%s'", ffxOptions.debugMenu);
        }
        ffxOptions.debugMenu = 0;
    }
    if (s_CliPending != FFX_DBG_NONE &&
        ffxVsyncCount >= ffxOptions.probeAt + (s_CliPending == FFX_DBG_BLITZ_DUMP_STATE ? 240u : 0u) &&
        g_CdSys.groupOffsets && g_TkSceneActive && !g_TkEventJumpRequest) {
        action = s_CliPending;
        s_CliPending = FFX_DBG_NONE;
        executeAction((FfxDebugAction)action);
    }

    /* Queued Escape-menu debug action */
    action = s_PendingAction;
    if (action != FFX_DBG_NONE) {
        s_PendingAction = FFX_DBG_NONE;
        if (g_CdSys.groupOffsets) {
            executeAction((FfxDebugAction)action);
        }
    }

    /* Live battle debug flags (only touches game globals when active or transitioning back to 0) */
    syncBattleDebugFlags();

    /* Continuous Blitzball cheats when enabled */
    if (ffxDebugFlags.blitzCheats && (ffxFrameCount & 31) == 0) {
        int ev = TkGetNowEventJumpId();
        if (ev == 347 || ev == 62) {
            blitzMaxAurochs(1);
        }
    }
}

int ffxDebugOnMissingEvent(int eventId)
{
    char msg[64];

    ffxLog("debug: event %d is not present on this disc (stripped in retail); returning to Event 1", eventId);
    snprintf(msg, sizeof(msg), "EVENT %d NOT ON DISC", eventId);
    showToast(msg);
    return eventId != 1 && eventPresent(1);
}
