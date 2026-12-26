#ifndef FFX_MENU_SOUND_H
#define FFX_MENU_SOUND_H

/* Sounds of the menu for SndSepPlaySimple, named after the places that play them. */
#define MENU_SE_CURSOR 0x80000001 /* also the choice of an entry */
#define MENU_SE_ERROR 0x80000003 /* cannot be chosen */
#define MENU_SE_CANCEL 0x80000004 /* also a change of the page or character */
/* The sound with this number of the bank that all these are in: bit 31 set, as an int (with 0x80000000 menu_list_draw is 25 off). */
#define MENU_SE_NUMBER(number) ((number) | (-0x7FFFFFFF - 1))
#define MENU_SE_GIL 0x8000000E /* bought or sold */
#define MENU_SE_LEVEL_UP 0x80000017 /* a character gets a sphere level */
#define MENU_SE_COUNT 0x80000018 /* runs while AP or gil are counted, until SndSepStop */
#define MENU_SE_EQUIP 0x80000038
#define MENU_SE_HEAL 0x80000062 /* an item or command gives HP or MP back */
#define MENU_SE_KAIZOU 0x80000063 /* an ability is put on a piece of equipment */
#define MENU_SE_OVERDRIVE_MODE 0x80000064 /* another mode is set */
#define MENU_SE_LEARN 0x80000066 /* an aeon learns an ability */
#define MENU_SE_RAISE 0x80000067 /* a value of an aeon is raised */

/* DEBT(TYPE): these callers were compiled for an int result. The definition fits int as well, but with int in the
 * prototype TkBtlEndCtrl, TkMenuCtrlConfig and TkMenuCtrlStatus change (33, 6 and 2 lines): they need void. */
#define PLAY_SE(h) EE_PROTO(int (*)(int), SndSepPlaySimple)(h)

#endif
