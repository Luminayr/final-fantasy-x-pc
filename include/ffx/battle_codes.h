#ifndef FFX_BATTLE_CODES_H
#define FFX_BATTLE_CODES_H

/* Numbers of the battle: aeons, commands, texts and their files, marks of the enemies. */

/* Character numbers of the aeons, behind the party */
enum {
    SUMMON_ID_FIRST = 8,
    SUMMON_ID_YOJIMBO = 14, SUMMON_ID_CINDY = 15, SUMMON_ID_SANDY = 16, SUMMON_ID_MINDY = 17,
    SUMMON_ID_END = 18
};

/* Commands that the battle menu treats on their own; names from the command table of the game */
enum {
    BTL_COMMAND_SWITCH = 0x3002,
    BTL_COMMAND_SPARE_CHANGE = 0x3024, BTL_COMMAND_BRIBE = 0x302A,
    BTL_COMMAND_DISMISS = 0x3056,
    BTL_COMMAND_MAGUS_SISTERS = 0x30FF, /* stands for the three together */
    BTL_COMMAND_SUMMON = 0x3117, BTL_COMMAND_GRAND_SUMMON = 0x3118,
    BTL_COMMAND_PAY = 0x3123 /* Yojimbo */
};

/* Texts of MsGetRomBtlText, named after what they say */
enum {
    BTL_TEXT_PREEMPTIVE = 0x3002, BTL_TEXT_AMBUSH = 0x3003,
    BTL_TEXT_STOLE_ITEM = 0x3005, BTL_TEXT_STOLE_ITEMS = 0x3006,
    BTL_TEXT_STEAL_FAILED = 0x3007, BTL_TEXT_NOTHING_TO_STEAL = 0x3008,
    BTL_TEXT_CAPTURED = 0x300A, BTL_TEXT_CAPTURE_LIMIT = 0x300B, BTL_TEXT_CANNOT_CAPTURE = 0x300C,
    BTL_TEXT_LEARNED_COMMAND = 0x300D, BTL_TEXT_OUT_OF_RANGE = 0x300E, BTL_TEXT_LEARNED_MODE = 0x300F,
    BTL_TEXT_HOW_MUCH = 0x3014, BTL_TEXT_GIL_LEFT = 0x3015,
    BTL_TEXT_COPYCAT_FAILED = 0x3016, BTL_TEXT_MIX_FAILED = 0x3017,
    BTL_TEXT_STOLE_GIL = 0x3018, BTL_TEXT_STEAL_GIL_FAILED = 0x3019, BTL_TEXT_NO_GIL_LEFT = 0x301A
};

/* The text files of the menus, first argument of MsMenuGetText and MsMenuGetHelp; named after the functions that read them (TOMenuGet...Mes).
 * Both take the English file of the save, config and main texts by themselves if the config asks for it. */
enum {
    MENU_TEXT_BATTLE = 0, MENU_TEXT_MENU1 = 1, MENU_TEXT_MENU2 = 2, MENU_TEXT_SAVE = 3, MENU_TEXT_BTL_END = 4, MENU_TEXT_ARMS = 5,
    MENU_TEXT_BUILD = 6, MENU_TEXT_CONFIG = 7, MENU_TEXT_ITEM = 8, MENU_TEXT_MAIN = 9, MENU_TEXT_NAME = 10, MENU_TEXT_STATUS = 11,
    MENU_TEXT_SUMMON = 12, MENU_TEXT_CONFIG_ENGLISH = 14, MENU_TEXT_MAIN_ENGLISH = 15, MENU_TEXT_SAVE_ENGLISH = 16
};

/* Texts of MENU_TEXT_MENU1 */
enum {
    BTL_TEXT_LIMIT_MODE = 0x1033, /* names of the overdrive modes: the number of the mode is added */
    BTL_TEXT_BOSS = 0x1047, BTL_TEXT_BOSS_NUMBER = 0x1048, BTL_TEXT_NAME_SEPARATOR = 0x1049 /* in front of the name of an enemy, see TOBtlSetTargetHelpMes */
};

/* The enemies among the characters go from BTL_MON_TOP (types_battle.h) to this one, which is not one of them */
enum { BTL_MON_END = 28 };

/* Kinds of pictures for the enemies in the turn list, MsGetRamChrIconType. The others get the picture of an enemy aeon. */
enum {
    ENEMY_ICON_LETTER = 0x14, ENEMY_ICON_BOSS = 0x15, ENEMY_ICON_BOSS_NUMBER = 0x16,
    ENEMY_ICON_CID = 0x17 /* his own face; only his monster file (149) has the type */
};

#endif
