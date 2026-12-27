#ifndef FFX_DEBUG_MENUS_H
#define FFX_DEBUG_MENUS_H

/* Original in-game debug menus, built-in engine debug commands/flags, and Blitzball cheats.
 *
 * Everything defaults to OFF/inactive so deterministic --pad/--clock/headless runs remain
 * 100% bit-identical unless explicitly triggered from the Escape menu or CLI (--debug-menu,
 * --blitz-cheats). */

typedef enum FfxDebugAction {
    FFX_DBG_NONE = 0,

    /* Original in-game debug & special events (group 12) */
    FFX_DBG_EVENT_DEV_MENU,         /* Event 1: Square Developer Debug Menu (katano/ishii/menu/.../nakazawa) */
    FFX_DBG_EVENT_BOOT_ROOM,        /* Event 0: Debug Boot Room (map 1, original ffx_debugmode startup) */
    FFX_DBG_EVENT_BLITZ_STADIUM,    /* Event 347: Blitzball Stadium Menu (League/Tournament/Exhibition/Team Data) */
    FFX_DBG_EVENT_BLITZ_TUTORIAL,   /* Event 355: Blitzball Tutorial Menu */
    FFX_DBG_EVENT_AIRSHIP_BRIDGE,   /* Event 322: Fahrenheit Airship Bridge */
    FFX_DBG_EVENT_NEW_GAME,         /* Event 23: New Game / Sphere Grid Selection */

    /* Version-specific sub-debug events referenced by Event 1 (present on JP/USA/beta/prototype discs) */
    FFX_DBG_EVENT_SAMPLE,           /* Event 2: Sample Debug */
    FFX_DBG_EVENT_SAMPLE2,          /* Event 3: Sample 2 Debug */
    FFX_DBG_EVENT_SASAOKA_EV,       /* Event 4: Sasaoka Event Debug */
    FFX_DBG_EVENT_KATANO,           /* Event 5: Katano Event Debug */
    FFX_DBG_EVENT_CAMERA,           /* Event 6: Camera Debug */
    FFX_DBG_EVENT_SUGIMOTO,         /* Event 7: Sugimoto Debug */
    FFX_DBG_EVENT_DEBUG8,           /* Event 8: Version Debug 8 */
    FFX_DBG_EVENT_SOUND,            /* Event 9: Sound Debug */
    FFX_DBG_EVENT_YANAGIMACHI,      /* Event 10: Yanagimachi Field Debug */
    FFX_DBG_EVENT_SASAOKA,          /* Event 11: Sasaoka Movie/Map Debug */
    FFX_DBG_EVENT_DEBUG12,          /* Event 12: Version Debug 12 */
    FFX_DBG_EVENT_MINEKAWA,         /* Event 13: Minekawa Sound Debug */
    FFX_DBG_EVENT_MENU_TEST,        /* Event 14: Menu Debug */
    FFX_DBG_EVENT_ISHII,            /* Event 15: Ishii Field Debug */
    FFX_DBG_EVENT_NAKAZAWA,         /* Event 25: Nakazawa Test Map */
    FFX_DBG_EVENT_MONSTER_SPHERE,   /* Event 378: Monster / Sphere Grid Test */
    FFX_DBG_EVENT_CUSTOM,           /* Arbitrary event:<N> jump (any version/disc) */

    /* Original built-in system menus via Sg_MenuSetReserve */
    FFX_DBG_MENU_SAVE,              /* TK_MENU_MODE_SAVE: Save Anywhere */
    FFX_DBG_MENU_LOAD,              /* TK_MENU_MODE_LOAD: Load Game */
    FFX_DBG_MENU_ITEM_SHOP,         /* TK_MENU_MODE_ITEM_SHOP: Item Shop */
    FFX_DBG_MENU_WEAPON_SHOP,       /* TK_MENU_MODE_WEAPON_SHOP: Weapon Shop */
    FFX_DBG_MENU_NAME_ENTRY,        /* TK_MENU_MODE_NAME_ENTRY: Name Entry (Tidus) */

    /* Original built-in MsDebug* / Atel party & battle commands */
    FFX_DBG_CMD_FULL_PARTY,         /* MsDebugFullMember + MsDebugFullSummon */
    FFX_DBG_CMD_FULL_STATS,         /* MsDebugFullStats (99999 HP, 9999 MP, 255 stats) */
    FFX_DBG_CMD_FULL_COMMANDS,      /* MsDebugFullCommand (all abilities, magic, overdrives) */
    FFX_DBG_CMD_FULL_ITEMS,         /* MsDebugFullItem (all 112 items x 99) */
    FFX_DBG_CMD_MAX_GIL_SP,         /* MsDebugFullGill + MsDebugSetAllSP (999,999,899 Gil & 98 S.Lv) */
    FFX_DBG_CMD_ALL_ALBHED,         /* All 26 Al Bhed Primers (Native_c028_ImportantSetAll) */
    FFX_DBG_CMD_OVERDRIVE_MODES,    /* MsDebugAbilityOne (1 use to learn all Overdrive modes) */
    FFX_DBG_CMD_WEAK_MONSTERS,      /* MsDebugWeakMonsters(1) (enemies 1 HP in battle) */
    FFX_DBG_CMD_HEAL_PARTY,         /* MsDebugWeakParty(0) (full heal party in battle) */

    /* Blitzball one-shot cheat commands */
    FFX_DBG_BLITZ_MAX_TEAM,         /* Max Aurochs Level (99), EXP, Contracts (99), All Techs */
    FFX_DBG_BLITZ_ALL_TECHS,        /* Unlock all 60 Blitzball Techs for all players */
    FFX_DBG_BLITZ_DUMP_STATE,       /* Log Blitzball save state diagnostics (internal/CLI) */

    FFX_DBG_ACTION_COUNT
} FfxDebugAction;

/* Bitmask bits for version-specific debug events present on the loaded disc */
enum {
    FFX_DBG_DISC_EVENT_0   = 1u << 0,
    FFX_DBG_DISC_EVENT_1   = 1u << 1,
    FFX_DBG_DISC_EVENT_5   = 1u << 2,
    FFX_DBG_DISC_EVENT_9   = 1u << 3,
    FFX_DBG_DISC_EVENT_10  = 1u << 4,
    FFX_DBG_DISC_EVENT_11  = 1u << 5,
    FFX_DBG_DISC_EVENT_13  = 1u << 6,
    FFX_DBG_DISC_EVENT_14  = 1u << 7,
    FFX_DBG_DISC_EVENT_15  = 1u << 8,
    FFX_DBG_DISC_EVENT_25  = 1u << 9,
    FFX_DBG_DISC_EVENT_347 = 1u << 10,
    FFX_DBG_DISC_EVENT_355 = 1u << 11,
    FFX_DBG_DISC_EVENT_378 = 1u << 12,
    FFX_DBG_DISC_EVENT_2   = 1u << 13,
    FFX_DBG_DISC_EVENT_3   = 1u << 14,
    FFX_DBG_DISC_EVENT_4   = 1u << 15,
    FFX_DBG_DISC_EVENT_6   = 1u << 16,
    FFX_DBG_DISC_EVENT_7   = 1u << 17,
    FFX_DBG_DISC_EVENT_8   = 1u << 18,
    FFX_DBG_DISC_EVENT_12  = 1u << 19
};

typedef struct FfxDebugFlags {
    int engineDebug;      /* ffx_debugmode (free camera, Sg_DbDraw wireframes, debug hooks) */
    int effectDebug;      /* g_OpDebugMode (original particle/effect debugger) */
    int menuDebugHud;     /* g_TODebugPrintFlag (original shop/menu/pad debug overlay) */
    int invincible;       /* g_BtlDebugNoDamageParty */
    int freeMp;           /* g_BtlDebugFreeMp + g_BtlDebugNoCost */
    int alwaysCrit;       /* g_BtlDebugAlwaysHit + g_BtlDebugAlwaysCrit */
    int fixedDamage;      /* 0=Off, 1=9,999 (g_BtlDebugDamage10000), 2=99,999 (g_BtlDebugDamage100000) */
    int apGil100x;        /* g_BtlDebugApX100 + g_BtlDebugGilX100 */
    int rareSteal;        /* g_BtlDebugRareSteal */
    int firstStrike;      /* g_BtlFirstAttackSet */
    int blitzCheats;      /* Continuous Blitzball cheats (Lv 99 Aurochs, all techs, max contracts) */
} FfxDebugFlags;

extern FfxDebugFlags ffxDebugFlags;

/* Queue a debug action to execute safely on the game thread at the next frame boundary. */
void ffxDebugRequest(FfxDebugAction action);

/* Parse a CLI --debug-menu NAME argument. Returns FFX_DBG_NONE on unknown name. */
FfxDebugAction ffxDebugParseName(const char *name);

/* Query bitmask of original debug events present on the currently loaded disc. */
unsigned int ffxDebugDiscMask(void);

/* Called once per frame on the game thread (from sceGsSwapDBuffDc).
 * Zero overhead when no debug action or flag is active. */
void ffxDebugMenusTick(void);

/* Called from AtelEventSetUp when an event header is missing on a retail disc.
 * Returns 1 if recovery was handled (reloading Event 1), 0 otherwise. */
int ffxDebugOnMissingEvent(int eventId);

#endif
