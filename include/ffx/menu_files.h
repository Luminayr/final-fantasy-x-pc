#ifndef FFX_MENU_FILES_H
#define FFX_MENU_FILES_H

/* Groups of the menu files, first argument of TODVDFileRead, TODVDFileReadAuto and TODVDFileStartRead */
enum {
    MENU_FILES_ENGLISH = 4,
    MENU_FILES_MAIN = 0x12 /* the language of the disc, and what does not depend on a language */
};

/* Their files. Named after the buffers they are read to, only the last one after its picture. */
enum {
    MENU_FILE_FONT = 0,
    MENU_FILE_MACRO_DIC = 4,
    MENU_FILE_ALBHED_TABLE = 5,
    MENU_FILE_CHANGE_MACRO = 6,
    MENU_FILE_SJIS_TABLE = 7,
    MENU_FILE_CLUT_PACK = 8,
    MENU_FILE_BTL_MENU_TEX = 0xA,
    MENU_FILE_MENU_TEX = 0xB,
    MENU_FILE_ATEL_SCRIPT = 0xC,
    MENU_FILE_ATEL_TEXT = 0xD,
    MENU_FILE_ICON_TEX = 0xE,
    MENU_FILE_STR_TEX = 0xF,
    MENU_FILE_FACE_TEX = 0x10,
    MENU_FILE_SUMMON_FACE_TEX = 0x11,
    MENU_FILE_SMALL_FACE_TEX = 0x12,
    MENU_FILE_ASCII_FONT_TEX = 0x13, /* g_TOTextureImage */
    MENU_FILE_SEQ_SYSTEM = 0x14,
    MENU_FILE_SEQ_MENU = 0x15,
    MENU_FILE_SEQ_BATTLE = 0x16,
    MENU_FILE_WORLD_MAP_TEX = 0x17
};

#endif /* FFX_MENU_FILES_H */
