#ifndef FFX_OVERLAY_BATTLE_LIST_H
#define FFX_OVERLAY_BATTLE_LIST_H

/* Which characters MsGetBattleList returns; the modes that the effects use. */
enum BattleListMode {
    BATTLE_LIST_PARTY = 9,      /* characters and aeons that are active and have not escaped, the party first;
                                 * also the character that an aeon has replaced */
    BATTLE_LIST_MONSTERS = 11,  /* monsters that are in use and active and have not escaped */
    BATTLE_LIST_ALL = 16        /* list 9, then list 11 */
};

#endif
