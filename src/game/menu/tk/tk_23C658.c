/* tu_265 0x23c658-0x23cbd0: medium; ~TOClearMessageWindowForMenu (config/tu_map.tsv) */
/* Controls the menu tutorials (menu mode TK_MENU_MODE_TUTO). It backs up the save data, reads a prepared save from
 * the disc over it but keeps the current character names, portrait and English setting, then asks the event script
 * for the tutorial and opens the menu it is about. Meanwhile the menu takes its input from the dummy controller. When
 * that menu closes, the real save data is put back. */
#include "common.h"
#include "ffx/menu_transition.h"
#include "ffx/atel_expansion.h"
#include "ffx/menu_aeon.h"
#include "ffx/menu_tk_ui_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/menu_tk_ext.h"
#include "ffx/particle_tables.h"
#include "ffx/tk_sprite.h"
#include "ffx/menu_screens.h"

void MenuTuto_RestoreNames(void)
{
    SaveData *save = TkGetSaveEventAddress();
    SaveData *backup = g_MenuTutoSaveBackupPtr;
    char *name;
    int offset;
    int chr;

    for (chr = 0; chr < 18; chr++) {
        name = MsGetSaveChrName(chr);
        offset = name - (char *)&g_SaveData;
        strcpy(name, (char *)g_MenuTutoSaveBackupPtr + offset); /* DEBT(CAST): the same bytes in the backup copy of g_SaveData */
    }
    save->alternatePortrait = backup->alternatePortrait;
}

typedef struct TutoEntry {
    s32 menu;
    s32 request; /* sent to the script when the menu opens */
    s32 readGroup; /* save data of the tutorial */
    s32 readIndex;
} TutoEntry;

/* Both in-memory copies use doubleword transfers. */
typedef union AlignedSaveData {
    SaveData data;
    u64 alignment;
} AlignedSaveData;

extern SaveFile *g_TkMenuTutoBuffer;
extern AlignedSaveData g_TkMenuTutoSaveDataBackup;
extern TutoEntry g_TkMenuTutoTable[];
extern char g_TkMenuTutoSaveReadDoneMsg[];
extern char g_TkMenuTutoRequestFmt[];
extern char g_TkMenuTutoOpenMenuFmt[];
extern char g_TkMenuTutoPlayerCountFmt[];
extern char g_TkMenuTutoSummonCountFmt[];
extern char g_TkMenuTutoTermMsg[];
extern char g_TkMenuTutoMaskFmt[];

/* Steps of TkMenuCtrlTuto, in order from 0: a menu runs on the save data of the tutorial, then the own data come back */
enum {
    TUTO_START, TUTO_START_2, TUTO_WAIT_READ, TUTO_READ_SAVE, TUTO_WAIT_SAVE, TUTO_OPEN_MENU, TUTO_RUN, TUTO_RUN_2,
    TUTO_CLOSE, TUTO_CLOSE_2, TUTO_END
};

void TkMenuCtrlTuto(V5Proc *task)
{
    int i;
    s32 *state;

    i = TkGetLastSyncVCounter() - 1;
    for (i = -i; i <= 0; i++) {
        TkGetControlerTrigHist(0, 0, i);
    }
    state = &task->state;
    switch (task->state) {
    case TUTO_START:
        TkMenuSetDummyControlerFlag(1);
        *state = TUTO_START_2;
        break;
    case TUTO_START_2:
        *state = TUTO_WAIT_READ;
        break;
    case TUTO_WAIT_READ:
        if (TOMenuGetFirstReadEndFlag() != 0) {
            *state = TUTO_READ_SAVE;
        }
        break;
    case TUTO_READ_SAVE:
        g_TkMenuTutoBuffer = TOMenuGetAbilitymapWorkAdrs_thunk();
        g_MenuTutoSaveBackupPtr = &g_TkMenuTutoSaveDataBackup.data;
        g_TkMenuTutoSaveDataBackup = *(AlignedSaveData *)&g_SaveData; /* DEBT(CAST): preserve aligned doubleword backup transfers. */
        MENU_READ_AND_SET_STATE(g_TkMenuTutoTable[g_TkMenuTutoIndex].readGroup, g_TkMenuTutoTable[g_TkMenuTutoIndex].readIndex, g_TkMenuTutoBuffer, state, TUTO_WAIT_SAVE);
        break;
    case TUTO_WAIT_SAVE:
        {
            int english = MsGetSaveConfigEnglish();
            if (TkCdReadSync(1) != 0) {
                break;
            }
            printf(g_TkMenuTutoSaveReadDoneMsg);
            memcpy(&g_SaveData, &g_TkMenuTutoBuffer->body, sizeof(SaveData));
            MsSetSaveConfigEnglish(english);
            MenuTuto_RestoreNames();
            TkMenuRefreshPartyList();
            TkMenuUpdateAllPara();
            TkMsSetSaveParamAll();
            *state = TUTO_OPEN_MENU;
        }
        break;
    case TUTO_OPEN_MENU:
        TOMenuAtelReq(1, 0, g_TkMenuTutoTable[g_TkMenuTutoIndex].request);
        printf(g_TkMenuTutoRequestFmt, g_TkMenuTutoIndex, g_TkMenuTutoTable[g_TkMenuTutoIndex].request);
        TkMn2SetMainFrameRatioDiff(-16);
        TkMenuMainActiveMenu(g_TkMenuTutoTable[g_TkMenuTutoIndex].menu, 0);
        printf(g_TkMenuTutoOpenMenuFmt, g_TkMenuTutoTable[g_TkMenuTutoIndex].menu);
        printf(g_TkMenuTutoPlayerCountFmt, TkMenuGetPlayerListMax());
        printf(g_TkMenuTutoSummonCountFmt, TkMenuGetSummonListMax());
        *state = TUTO_RUN;
        break;
    case TUTO_RUN:
    case TUTO_RUN_2:
        if (((TkMenuMainGetMenuActiveMask() >> g_TkMenuTutoTable[g_TkMenuTutoIndex].menu) & 1) == 0) {
            *state = TUTO_CLOSE;
        }
        break;
    case TUTO_CLOSE:
        {
            int mask;
            SndSepLock(0);
            TkMn2SetMainFrameRatioDiff(16);
            mask = TkMenuMainGetMenuActiveMask();
            printf(g_TkMenuTutoTermMsg);
            printf(g_TkMenuTutoMaskFmt, mask);
            *state = TUTO_CLOSE_2;
        }
        break;
    case TUTO_CLOSE_2:
        *state = TUTO_END;
    case TUTO_END:
        TkMenuSetDummyControlerFlag(0);
        *(AlignedSaveData *)&g_SaveData = *(AlignedSaveData *)g_MenuTutoSaveBackupPtr; /* DEBT(CAST): preserve aligned doubleword restore transfers. */
        TkMenuRefreshPartyList();
        TkMenuUpdateAllPara();
        TkMsSetSaveParamAll();
        TkMenuMainRemoveMenu(TK_MENU_TUTO);
        break;
    }
}

void MenuTuto_DrawNop(void) {
}

void MenuTuto_ResetStep(V5Proc *task) { task->state = TUTO_START; }

void MenuTuto_SetChoice(V5Proc *task, int index) {
    g_TkMenuTutoActive = 1;
    g_TkMenuTutoIndex = index;
}

void MenuTuto_SleepNop(void) {
}

void MenuTuto_ClearChosen(void) {
    g_TkMenuTutoActive = 0;
}
