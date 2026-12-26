/* tu_271 0x249328-0x249928: low; ~Tk (config/tu_map.tsv) */
/* Text access for the menu screens. Each text table (main, item, save, equipment, config, status, aeon and others)
 * has one small function for its labels and one for its help lines, through MsMenuGetText and MsMenuGetHelp. The
 * hiragana setting of the save data selects the text variant; the help of the config screen also has a table for the
 * English setting. The last three functions return the help and name of a key item and the name of a player command. */
#include "common.h"
#include "ffx/menu_tk_ui_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/menu_aeon.h"
#include "ffx/particle_tables.h"
#include "ffx/tk_sprite.h"
#include "ffx/menu_tk_ext.h"
#include "ffx/status_history.h"
#include "ffx/battle_codes.h"

u8 *TkMenuMainMes(int id) { return MsMenuGetText(MENU_TEXT_MAIN, id, MsGetSaveConfigHiragana()); }

u8 *TkMenuMenu1Mes(int id) { return MsMenuGetText(MENU_TEXT_MENU1, id, MsGetSaveConfigHiragana()); }

u8 *TkMenuMenu2Mes(int id) { return MsMenuGetText(MENU_TEXT_MENU2, id, MsGetSaveConfigHiragana()); }

u8 *TkMenuSaveMes(int id) { return MsMenuGetText(MENU_TEXT_SAVE, id, MsGetSaveConfigHiragana()); }

u8 *TkMenuBuildMes(int id) { return MsMenuGetText(MENU_TEXT_BUILD, id, MsGetSaveConfigHiragana()); }

u8 *TkMenuConfigMes(int id) { return MsMenuGetText(MENU_TEXT_CONFIG, id, MsGetSaveConfigHiragana()); }

u8 *TkMenuItemMes(int id) { return MsMenuGetText(MENU_TEXT_ITEM, id, MsGetSaveConfigHiragana()); }

u8 *TkMenuNameMes(int id) { return MsMenuGetText(MENU_TEXT_NAME, id, MsGetSaveConfigHiragana()); }

u8 *TkMenuStatusMes(int id) { return MsMenuGetText(MENU_TEXT_STATUS, id, MsGetSaveConfigHiragana()); }

u8 *TkMenuSummonMes(int id) { return MsMenuGetText(MENU_TEXT_SUMMON, id, MsGetSaveConfigHiragana()); }

u8 *TkMenuArmsMes(int id) { return MsMenuGetText(MENU_TEXT_ARMS, id, MsGetSaveConfigHiragana()); }

u8 *TkMenuMainHelp(int id) { return MsMenuGetHelp(MENU_TEXT_MAIN, id, MsGetSaveConfigHiragana()); }

u8 *TkMenuMenu1Help(int id) { return MsMenuGetHelp(MENU_TEXT_MENU1, id, MsGetSaveConfigHiragana()); }

u8 *TkMenuMenu2Help(int id) { return MsMenuGetHelp(MENU_TEXT_MENU2, id, MsGetSaveConfigHiragana()); }

u8 *TkMenuSaveHelp(int id) { return MsMenuGetHelp(MENU_TEXT_SAVE, id, MsGetSaveConfigHiragana()); }

u8 *TkMenuBuildHelp(int id) { return MsMenuGetHelp(MENU_TEXT_BUILD, id, MsGetSaveConfigHiragana()); }

u8 *TkMenuConfigHelp(int id) {
    int hiragana = MsGetSaveConfigHiragana();

    if (MsGetSaveConfigEnglish() == 0) {
        return MsMenuGetHelp(MENU_TEXT_CONFIG, id, hiragana);
    }
    return MsMenuGetHelp(MENU_TEXT_CONFIG_ENGLISH, id, hiragana);
}

u8 *TkMenuItemHelp(int id) { return MsMenuGetHelp(MENU_TEXT_ITEM, id, MsGetSaveConfigHiragana()); }

u8 *TkMenuNameHelp(int id) { return MsMenuGetHelp(MENU_TEXT_NAME, id, MsGetSaveConfigHiragana()); }

u8 *TkMenuStatusHelp(int id) { return MsMenuGetHelp(MENU_TEXT_STATUS, id, MsGetSaveConfigHiragana()); }

u8 *TkMenuSummonHelp(int id) { return MsMenuGetHelp(MENU_TEXT_SUMMON, id, MsGetSaveConfigHiragana()); }

u8 *TkMenuArmsHelp(int id) { return MsMenuGetHelp(MENU_TEXT_ARMS, id, MsGetSaveConfigHiragana()); }

u8 *TkMenuGetImportantHelp(int id) {
    u8 *pos;
    int hiragana = AtelGetSaveConfigHiragana() != 0;
    KeyItemData *item = MsImportantPtr(id, &pos);

    pos += item->help.parts[hiragana].offset;
    return pos;
}

u8 *TkMenuGetImportantName(int id) {
    u8 *pos;
    int hiragana = AtelGetSaveConfigHiragana() != 0;
    KeyItemData *item = MsImportantPtr(id, &pos);

    pos += item->name.parts[hiragana].offset;
    return pos;
}

u8 *TkMenuGetCommandName(int id) {
    u8 *pos;
    int hiragana = AtelGetSaveConfigHiragana() != 0;
    PlayerCommandData *command = MsGetRomPlyCommand(id, &pos);

    pos += command->action.name.parts[hiragana].offset;
    return pos;
}
