#include "common.h"
#include "battle_list.h"

extern signed char *MsGetBattleList(int, int *);

int effect_chr_get_team_side(int chr_id)
{
    int party_count;
    int enemy_count;
    signed char *members;
    int i;

    members = MsGetBattleList(BATTLE_LIST_PARTY, &party_count);
    for (i = 0; i < party_count; i++) {
        if (chr_id == members[i]) {
            return 1;
        }
    }
    members = MsGetBattleList(BATTLE_LIST_MONSTERS, &enemy_count);
    for (i = 0; i < enemy_count; i++) {
        if (chr_id == members[i]) {
            return 0;
        }
    }
    return -1;
}
