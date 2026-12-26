#ifndef FFX_MENU_SCREENS_H
#define FFX_MENU_SCREENS_H

/* The screens of the main menu: index of g_TkMenuMainMenus, bit of g_TkMenuMainActiveMask, argument of TkMenuMainActiveMenu */
enum {
    TK_MENU_FIRST_READ = 0, /* reads the files of the menu */
    TK_MENU_MAIN = 1,
    TK_MENU_ABILITY = 2,
    TK_MENU_ITEM = 3,
    TK_MENU_EQUIP = 4,
    TK_MENU_STATUS = 6,
    TK_MENU_SUMMON = 7,
    TK_MENU_KAIZOU = 9, /* customize */
    TK_MENU_CONFIG = 10,
    TK_MENU_HELP = 11,
    TK_MENU_WEAPON_SHOP = 12,
    TK_MENU_ITEM_SHOP = 13,
    TK_MENU_NAME_ENTRY = 14,
    TK_MENU_LOAD = 15,
    TK_MENU_SAVE = 16,
    TK_MENU_BTL_END = 17,
    TK_MENU_ABILITY_MAP = 19,
    TK_MENU_HDD = 20,
    TK_MENU_LIMIT = 21, /* overdrive */
    TK_MENU_TUTO = 22, /* tutorial */
    TK_MENU_WORLD_MAP = 23,
    TK_MENU_MAX = 25
};

/* Entries of the main menu: TkMenuMainOption.menu, number of the text (TkMenuMainMes) and of the help line (TkMenuMainHelp) */
enum {
    TK_OPTION_ITEM = 0, TK_OPTION_ABILITY = 1, TK_OPTION_EQUIP = 2, TK_OPTION_ABILITY_MAP = 3,
    TK_OPTION_STATUS = 4, TK_OPTION_SUMMON = 5,
    TK_OPTION_FORMATION = 6, /* two characters change places, in this menu */
    TK_OPTION_KAIZOU = 7, TK_OPTION_CONFIG = 8, TK_OPTION_HELP = 9, TK_OPTION_LOAD = 10, TK_OPTION_SAVE = 11,
    TK_OPTION_ITEM_SHOP = 12, TK_OPTION_WEAPON_SHOP = 13, TK_OPTION_NAME_ENTRY = 14, TK_OPTION_LIMIT = 15,
    TK_OPTION_HDD = 20
};

/* No character, in SaveEquipment.equippedBy and as a member of the party */
enum { MENU_CHR_NONE = 0xFF };

/* Nothing: a hand or body without equipment (TkMenuGetWeapon, TkMenuGetArmor), an empty slot of a piece of equipment (0 is one too),
 * an empty place among the items, and a row without a recipe (MenuListRow.u.upgradeIndex) */
enum { MENU_GEAR_NONE = 0xFF, MENU_ABILITY_NONE = 0xFF, MENU_ITEM_NONE = 0xFF, MENU_UPGRADE_NONE = 0xFF };

/* The numbers of items, commands and abilities: the upper four bits say which table, the others the place in it */
#define MENU_ID_INDEX(id) ((id) & 0xFFF)

/* Most movements of the menus run from 0 to this value or back: Task.transition, Task.openRatio and others */
#define MENU_RATIO_ONE 0x1000
#define MENU_RATIO_STEP(frames) (MENU_RATIO_ONE / (frames)) /* for one frame, if the whole way takes so many */

/* A row in the lists of items, equipment and abilities */
enum { MENU_LIST_ROW_H = 0x20 };

/* Colour of the number fonts for amounts, prices, HP and MP */
enum { MENU_VALUE_CLUT = 0x25 };

/* Task.selection of the yes/no windows */
enum { ANSWER_YES = 0, ANSWER_NO = 1 };

/* prompt.style of the yes/no windows */
enum { PROMPT_PLAIN = 0, PROMPT_ICON = 1, PROMPT_SCENE = 2 /* a scene in place of the icon */ };

/* Task.switchMode of a command window: what L1 and R1 change */
enum { SUBCMD_SWITCH_PLAYER = 0, SUBCMD_SWITCH_SUMMON = 1, SUBCMD_SWITCH_NONE = 2 };

/* TkMenuStart: what to open, with an argument in the lower half. 0 opens the main menu. */
enum {
    TK_MENU_MODE_BTL_END = 0x10000,
    TK_MENU_MODE_ITEM_SHOP = 0x20000,
    TK_MENU_MODE_WEAPON_SHOP = 0x40000,
    TK_MENU_MODE_NAME_ENTRY = 0x80000,
    TK_MENU_MODE_SAVE = 0x100000,
    TK_MENU_MODE_LOAD = 0x200000,
    TK_MENU_MODE_HELP = 0x400000,
    TK_MENU_MODE_TUTO = 0x800000,
    TK_MENU_MODE_PAUSE = 0x1000000 /* argument not 0: a message in place of the pause sign, any button ends it */
};
#define TK_MENU_MODE_MASK 0xFFFF0000

/* Lists of TkMn2BuildItemList */
enum {
    TK_LIST_COMMAND = 0, /* of the character; Yuna: her aeons */
    TK_LIST_OVERDRIVE_MODE = 1,
    TK_LIST_SUMMON_COMMAND = 2,
    TK_LIST_SUMMON_GROW = 3, /* what an aeon can learn from the items at hand */
    TK_LIST_KAIZOU = 5,      /* abilities for a piece of equipment; the argument is its SaveEquipment * */
    TK_LIST_ITEM = 6,        /* only those for the menu can be chosen */
    TK_LIST_ITEM_SELL = 7,
    TK_LIST_WEAPON_SELL = 19,
    TK_LIST_EQUIP = 20, /* of the character; the argument is 0 for weapons, 1 for armor */
    TK_LIST_WEAPON_SELL_2 = 21
};

/* MenuListRow.state in these lists */
enum {
    TK_ROW_EMPTY = 0,
    TK_ROW_NORMAL = 1, /* command or equipment */
    TK_ROW_SUMMON = 2,
    TK_ROW_OVERDRIVE_MODE = 3,
    TK_ROW_GROW = 4,
    TK_ROW_GROW_LEARNED = 5,
    TK_ROW_GROW_LOCKED = 6, /* not for this aeon without the key item */
    TK_ROW_GROW_TOO_FEW = 7,
    TK_ROW_KAIZOU = 11,
    TK_ROW_KAIZOU_PRESENT = 12, /* the piece has this ability */
    TK_ROW_KAIZOU_13 = 13, /* nothing sets it, treated like PRESENT */
    TK_ROW_KAIZOU_TOO_FEW = 14,
    TK_ROW_KAIZOU_WEAKER = 15, /* the piece has a better or other one of the group */
    TK_ROW_KAIZOU_NO_SLOT = 16,
    TK_ROW_KAIZOU_UNKNOWN = 17, /* none of the items at hand */
    TK_ROW_ITEM = 18
};

/* Task.listMode, argument of MenuItem_OpenListWindow */
enum { TK_LIST_WINDOW_ITEM = 0, TK_LIST_WINDOW_IMPORTANT = 1, TK_LIST_WINDOW_ABILITY = 2 };

/* TkMenuItemRefresh: which items go into the list. 1, 2, 3 and 5 leave it empty. */
enum {
    TK_ITEMS_MENU = 0, /* all, only those for the menu can be chosen */
    TK_ITEMS_NONE_1 = 1, TK_ITEMS_NONE_2 = 2, TK_ITEMS_NONE_3 = 3, TK_ITEMS_NONE_5 = 5, /* the list stays empty */
    TK_ITEMS_ALL = 4,  /* all, each can be chosen */
    TK_ITEMS_SPHERE = 6
};

/* Window with the characters or aeons an item or ability is used on: arguments of MenuItem_OpenTargetWindow */
enum { TK_TARGET_PLAYER = 0, TK_TARGET_SUMMON = 1 };
enum { TK_TARGET_LEFT = 1, TK_TARGET_RIGHT = 2 }; /* side of the screen */

/* g_TkMenuTargetMode: what the item or ability does */
enum { TK_EFFECT_HP = 0, TK_EFFECT_MP = 1, TK_EFFECT_HP_MP = 2, TK_EFFECT_RENAME = 3 /* a new name for an aeon */ };

/* BattleActionData.menuTargetFlags, bit numbers and the bit that is tested as a mask */
enum { MENU_TARGET_RENAME_BIT = 4, MENU_TARGET_PLAYER_BIT = 6, MENU_TARGET_SUMMON_BIT = 7 };
#define MENU_TARGET_WORLD_MAP 8

#define IMPORTANT_ITEM_FIRST 0xA000 /* number of the first important item (key item) */

/* Mode of TkMn2DrawScissorWipeY and TkMenuDrawScissorWipeY: which part of an area may be drawn while one list takes the place of
 * another. The ratio goes up to MENU_RATIO_ONE; below 0 the new list comes from the top. */
enum { TK_WIPE_NONE = 0, TK_WIPE_IN = 1 /* the new list */, TK_WIPE_OUT = 2 /* the old one */ };

/* The picture, in pixels, and where its corner lies in the coordinates of the primitives (XYOFFSET, which counts 1/16 pixels) */
enum { MENU_SCREEN_W = 512, MENU_SCREEN_H = 416, MENU_ORIGIN_X = 0x700, MENU_ORIGIN_Y = 0x730 };

#endif
