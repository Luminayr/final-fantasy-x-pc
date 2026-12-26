#ifndef FFX_MENU_SHOP_H
#define FFX_MENU_SHOP_H

/* Numbers that the weapon shop (tk_237888.c) and the item shop (tk_23A450.c) have in common */

/* Texts of the shops for TkMenuMainMes and TkMenuMainHelp, named after their use */
enum {
    SHOP_TEXT_BUY = 0x16, SHOP_TEXT_SELL = 0x17, SHOP_TEXT_EXIT = 0x18, SHOP_TEXT_NO_ROOM = 0x19, SHOP_TEXT_NO_GIL = 0x1A,
    SHOP_TEXT_ASK_BUY = 0x1B, SHOP_TEXT_YES = 0x1C, SHOP_TEXT_NO = 0x1D, SHOP_TEXT_ASK_EQUIP = 0x28, SHOP_TEXT_ASK_SELL = 0x29,
    SHOP_TEXT_EQUIP_LOSES_HP = 0x31, SHOP_TEXT_EQUIP_LOSES_MP = 0x32, SHOP_TEXT_EQUIP_LOSES_BOTH = 0x33,
    SHOP_TEXT_WEAPON_IN_USE = 0x34, SHOP_TEXT_ARMOR_IN_USE = 0x35, SHOP_TEXT_NOT_FOR_SALE = 0x36
};

/* Lines of the command window of both shops */
enum { SHOP_LINE_BUY, SHOP_LINE_SELL, SHOP_LINE_EXIT };

/* Steps of the window that asks before buying and selling: for yes or no, in the item shop for the number */
enum {
    SHOP_CONFIRM_START, SHOP_CONFIRM_NEXT, SHOP_CONFIRM_OPEN, SHOP_CONFIRM_ASK,
    SHOP_CONFIRM_ACCEPT, SHOP_CONFIRM_ACCEPTED, SHOP_CONFIRM_REJECT, SHOP_CONFIRM_REJECTED
};

/* The files of the shops: TkCdSize(SHOP_FILE_GROUP, part) */
enum {
    SHOP_FILE_GROUP = 0x2F,
    SHOP_FILE_ABILITY_PRICES = 0, SHOP_FILE_ITEM_PRICES = 1, SHOP_FILE_WEAPON_STOCK = 2, SHOP_FILE_ITEM_STOCK = 3, SHOP_FILE_WEAPONS = 4
};

/* What other equipment would lower: result of MenuWShop_EquipLoss, also asked in the equipment menu */
enum { EQUIP_LOSES_HP = 1, EQUIP_LOSES_MP = 2 };

#endif
