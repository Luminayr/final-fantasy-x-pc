#ifndef FFX_MESSAGE_CODES_H
#define FFX_MESSAGE_CODES_H

/* Codes in the texts of messages and menus. From 0x30 up a byte is a character, 0x24 to 0x2F are the first of two
 * bytes of one. The codes from 7 to 0x23 have a second byte too, except 0xC, 0xF and 0x11 (TOSkipCode). The names follow
 * what TOSetDrawInfo, the measuring functions of mes.c and TOGetChangeMacroAddress do with them. */
enum {
    MESSAGE_END = 0,
    MESSAGE_PAGE = 1, MESSAGE_PAGE_2 = 2,       /* end of a page; no difference between the two is known */
    MESSAGE_NEWLINE = 3,
    MESSAGE_POSITION = 7,                       /* second byte: MESSAGE_POSITION_... */
    MESSAGE_WAIT = 9,                           /* second byte: MESSAGE_WAIT_... */
    MESSAGE_COLOR = 0xA,                        /* second byte: lower half - 1 and upper half - 4 are the two halves of TextItem.clut */
    MESSAGE_BUTTON = 0xB,                       /* icon of a pad button */
    MESSAGE_FONT = 0xE,                         /* second byte: MESSAGE_FONT_... */
    MESSAGE_INPUT = 0x10,                       /* second byte: MESSAGE_INPUT_... */
    MESSAGE_MACRO_COMMAND = 0x12,               /* 0x12 to 0x23: a text from elsewhere, TOGetChangeMacroAddress */
    MESSAGE_MACRO_CHARACTER = 0x13,
    MESSAGE_MACRO_14 = 0x14, MESSAGE_MACRO_15 = 0x15, /* nothing is done for these two and 0x18 */
    MESSAGE_MACRO_ITEM = 0x16, MESSAGE_MACRO_ITEM_2 = 0x17,
    MESSAGE_MACRO_18 = 0x18,
    /* Sections of the macro dictionary (MacroDic). They are counted from MESSAGE_MACRO_CHARACTER on. */
    MESSAGE_MACRO_DIC_6 = 0x19, MESSAGE_MACRO_DIC_7 = 0x1A, MESSAGE_MACRO_DIC_8 = 0x1B, MESSAGE_MACRO_DIC_9 = 0x1C,
    MESSAGE_MACRO_DIC_10 = 0x1D, MESSAGE_MACRO_DIC_11 = 0x1E, MESSAGE_MACRO_DIC_12 = 0x1F, MESSAGE_MACRO_DIC_13 = 0x20,
    MESSAGE_MACRO_DIC_14 = 0x21, MESSAGE_MACRO_DIC_15 = 0x22,
    MESSAGE_MACRO_KEY_ITEM = 0x23
};

/* MESSAGE_INPUT encodes one to eight digits starting here. Width measurement
 * also accepts 0x58 through 0x5F, which the drawing code skips. */
enum {
    MESSAGE_INPUT_FIRST_CHOICE = 0x30, MESSAGE_INPUT_ONE_DIGIT = 0x50,
    MESSAGE_INPUT_DIGITS = 8, MESSAGE_INPUT_END = 0xFF
};
enum { MESSAGE_FONT_ITALIC = 0x40, MESSAGE_FONT_EDGE = 0x41 };

/* First of the two bytes of a character, two or four numbers for each font (TO_FONT_...). A sheet has 0xD0 characters.
 * MESSAGE_SHEET_MAIN is the second sheet of the main font, the first needs no such byte. */
enum {
    MESSAGE_SHEET_MENU = 0x26, MESSAGE_SHEET_BATTLE = 0x28, MESSAGE_SHEET_EVENT = 0x2A, MESSAGE_SHEET_MAIN = 0x2C,
    MESSAGE_SHEET_CHARACTERS = 0xD0
};

/* Characters: everything from MESSAGE_CHARACTER_FIRST up. The digits come first, then the space. */
enum {
    MESSAGE_CHARACTER_FIRST = 0x30, MESSAGE_CHARACTER_0 = 0x30, MESSAGE_CHARACTER_SPACE = 0x3A, MESSAGE_CHARACTER_COMMA = 0x46
};

/* The letters, which the languages with Latin letters have here, and the kana of the Japanese font (_KANA is the first that
 * TOConvAlbhedWord looks up, what follows from _KANA_END on it leaves alone) */
enum {
    MESSAGE_CHARACTER_A = 0x50, MESSAGE_CHARACTER_Z = 0x69, MESSAGE_CHARACTER_SMALL_A = 0x70, MESSAGE_CHARACTER_SMALL_Z = 0x89,
    MESSAGE_CHARACTER_KANA = 0x5F, MESSAGE_CHARACTER_KANA_END = 0xAF
};

/* Second byte of MESSAGE_POSITION. From _X to 0xBF: four times the rest is the new x; 0xE1 to 0xEF: 1 to 15 further. */
enum {
    MESSAGE_POSITION_CENTER = 0x31, MESSAGE_POSITION_RIGHT = 0x32, MESSAGE_POSITION_CENTER_FIRST = 0x38,
    MESSAGE_POSITION_X = 0x40, MESSAGE_POSITION_X_END = 0xC0,
    MESSAGE_POSITION_FURTHER = 0xE0, MESSAGE_POSITION_FURTHER_END = 0xF0
};

/* Second byte of MESSAGE_WAIT: the characters in a second are added to _SPEED, the frames to wait to _FRAMES */
enum { MESSAGE_WAIT_NO_LIMIT = 0x30, MESSAGE_WAIT_SPEED = 0x30, MESSAGE_WAIT_FRAMES = 0xC0 };

/* Second byte of MESSAGE_FONT: _MODE and TextItem.fontMode, or the beginning and the end of slanted characters */
enum {
    MESSAGE_FONT_MODE = 0x30, MESSAGE_FONT_MODE_END = 0x34, MESSAGE_FONT_ITALIC_END = 0x41
};

/* Second byte of MESSAGE_INPUT: a choice begins, _ENTRY and its number; the choice ends; or a number to enter, which has
 * one digit with MESSAGE_INPUT_ONE_DIGIT, two with the next and so on. */
enum {
    MESSAGE_INPUT_ENTRY = 0x30, MESSAGE_INPUT_ENTRY_END = 0xFF,
    MESSAGE_INPUT_DIGITS_END = 0x60, MESSAGE_INPUT_DIGITS_MAX = 8
};

/* Second byte of MESSAGE_MACRO_COMMAND: _ARG and the number of an argument (MenuMacroArg), or _TEXT and the number of a
 * text in the change macro table */
enum { MESSAGE_MACRO_ARG = 0x30, MESSAGE_MACRO_TEXT = 0x50 };

/* MenuMacroArg.type: what its value stands for. A code from MESSAGE_MACRO_CHARACTER to _KEY_ITEM is a type too, the value
 * is the second byte then. */
enum {
    MACRO_ARG_NONE = -1, MACRO_ARG_TEXT = 0,
    MACRO_ARG_NUMBER = 1, MACRO_ARG_NUMBER_COMMAS = 2,         /* 1,234,567 */
    MACRO_ARG_DIGITS = 0x2B, MACRO_ARG_DIGITS_LAST = 0x32,     /* one digit to eight */
    MACRO_ARG_ITEM = 0x33, MACRO_ARG_EQUIPMENT = 0x34, MACRO_ARG_COMMAND = 0x35, MACRO_ARG_ABILITY = 0x36,
    MACRO_ARG_TREASURE = 0x37                                  /* MsFieldItemGetMes; only if it is a single thing */
};

/* Flags of TOSetMessageType beside MESSAGE_ALBHED. The lowest four bits are the type of the window. */
enum {
    MESSAGE_TYPE_MASK = 0xF, MESSAGE_TYPE_AUTO_PAGE = 0x400, MESSAGE_TYPE_ALWAYS_DRAW = 0x1000, MESSAGE_TYPE_EDGE = 0x2000,
    MESSAGE_TYPE_ITALIC = 0x8000 /* only with MESSAGE_TYPE_EDGE or type 3 */
};
/* One of the types, that of the subtitles: they are not drawn if the save option for subtitles is off. */
enum { MESSAGE_TYPE_SUBTITLE = 2 };

/* Second byte of MESSAGE_BUTTON, see TOAdpButtonIconRGBA: a button, or the direction keys with the pressed ones as bits. What 0x60
 * shows is not known. */
enum {
    MESSAGE_BUTTON_FIRST = 0x30, MESSAGE_BUTTON_CIRCLE = 0x31, MESSAGE_BUTTON_CROSS = 0x32,
    MESSAGE_BUTTON_L1 = 0x34, MESSAGE_BUTTON_START = 0x38,
    MESSAGE_BUTTON_END = 0x3A,
    MESSAGE_BUTTON_DIRECTIONS = 0x40, MESSAGE_BUTTON_DIRECTIONS_END = 0x50, MESSAGE_BUTTON_60 = 0x60
};

/* What TOGetGroup makes of a code */
enum {
    MESSAGE_GROUP_BREAK = 1, MESSAGE_GROUP_CONTROL = 2, MESSAGE_GROUP_MACRO = 3, MESSAGE_GROUP_CHARACTER = 4
};

#endif /* FFX_MESSAGE_CODES_H */
