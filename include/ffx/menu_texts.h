#ifndef FFX_MENU_TEXTS_H
#define FFX_MENU_TEXTS_H

/* Texts of the aeon menu (tk_22CE70.c) and of customize (tk_2315E8.c) for TkMenuSummonMes, TkMenuSummonHelp and
 * TOMenuGetSummonMes, named after their use */
enum {
    SUMMON_TEXT_STATUS = 0, SUMMON_TEXT_LEARN = 1, SUMMON_TEXT_RAISE = 2, /* lines of the command window */
    SUMMON_TEXT_SHOW_ABILITIES = 5, /* the button for it */
    SUMMON_TEXT_TOO_FEW_ITEMS = 6,
    SUMMON_TEXT_CANNOT_LEARN = 7, SUMMON_TEXT_LEARNED = 8, /* the aeon has the ability */
    SUMMON_TEXT_AT_LIMIT = 9, /* enough items, but the value cannot rise */
    SUMMON_TEXT_ASK_LEARN = 0xA, SUMMON_TEXT_YES = 0xB, SUMMON_TEXT_NO = 0xC, SUMMON_TEXT_LEARN_DONE = 0xD,
    SUMMON_TEXT_ASK_RAISE = 0xE, SUMMON_TEXT_RAISE_DONE = 0xF,

    KAIZOU_TEXT_FIXED = 0x1A, /* equipment that cannot be customized */
    KAIZOU_TEXT_NO_SLOT = 0x1B, KAIZOU_TEXT_PRESENT = 0x1C, KAIZOU_TEXT_WEAKER = 0x1D,
    KAIZOU_TEXT_DONE = 0x1E, KAIZOU_TEXT_DONE_RENAMED = 0x1F, /* the equipment has another name now */
    KAIZOU_TEXT_ASK = 0x21
};

/* Texts of TkMenuStatusMes and TOMenuGetStatusMes. The first two are only a dash in the English texts. */
enum {
    STATUS_TEXT_OVERDRIVES = 2, STATUS_TEXT_OVERDRIVE_MODES = 3, /* lines of the overdrive menu */
    STATUS_TEXT_NO_EQUIPMENT = 0x17, STATUS_TEXT_AWAY = 0x18, /* an aeon that cannot be called yet */
    STATUS_TEXT_BATTLES_LEFT = 0x19                           /* battles until it can */
};

#endif
