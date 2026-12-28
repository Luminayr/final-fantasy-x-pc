/* One request per boot, using the same entries as the script VM. See tests/scenes.py. */
#include "platform.h"
#include "game_libc.h"
#include "ffx/globals.h"
#include "ffx/chr_cmd.h"
#include "ffx/atel_actor_table.h"
#include "ffx/menu_screens.h"
#include "game_libc_end.h"
#include <stdlib.h>
#include <string.h>

int CDfileSize_CD_EX(int group, int file);
void AtelSetEventJumpNoFade(int event, int entry);
void AtelMapLoad(int map);
void MsBattleExe(int flag, int field, int group, int member);
int MsBattleLabelExe(int label, int script, int kind);
BattleEncounterTable *MsBtlListEncount(int field);
BattleEncounterGroup *MsBtlListGroup(int field, int group);
int MsBtlListCDpos(int field, int *group, int *member);
BattleEncounterMember *MsFldGetScene(u32 label, int *field, int *group, int *member);
s8 MsBattleGetStatus(void);
void MsDebugFullMember(void);
void MsDebugFullStats(void);
void MsDebugFullSummon(void);
void MsDebugFullCommand(void);
void MsDebugFullItem(void);
void MsDebugFullGill(void);
void MsSetSavePartyMember(int, int, int);
void MsGetSavePartyMember(int *, int *, int *);
int AtelGetScenarioFlag(void);
extern int g_TkMenuMainActiveMask;

enum { EVENTS = 12, BATTLES = 14, MAPS = 19 };

static int files(int group)
{
    /* PAL disc groups 12 and 19 end at the next group. 15 has no files. */
    int next = group == BATTLES ? 16 : group + 1;

    return g_CdSys.groupOffsets[next] - g_CdSys.groupOffsets[group];
}

static int present(int group, int file)
{
    return file >= 0 && file < files(group) && CDfileSize_CD_EX(group, file) > 0;
}

static void inventory(void)
{
    int i, j, k;

    ffxLog("probe files %d %d %d fields %d", files(EVENTS), files(MAPS), files(BATTLES), btl.fieldCount);
    for (i = 0; i < files(EVENTS); i += 18) {
        if (present(EVENTS, i))
            ffxLog("disc event %d", i / 18);
    }
    for (i = 1; i < files(MAPS); i += 2) {
        if (present(MAPS, i))
            ffxLog("disc map %d bytes %d %d", i / 2, CDfileSize_CD_EX(MAPS, i - 1), CDfileSize_CD_EX(MAPS, i));
    }
    for (i = 0; i < files(BATTLES); i++) {
        if (present(BATTLES, i))
            ffxLog("disc scene %d", i);
    }
    for (i = 0; i < btl.fieldCount; i++) {
        BattleEncounterTable *table = MsBtlListEncount(i);
        for (j = 0; j < table->groupCount; j++) {
            BattleEncounterGroup *group = MsBtlListGroup(i, j);
            for (k = 0; k < group->memberCount; k++) {
                u32 label = ((u32)btl.fields[i].id << 16) | group->members[k].sceneId;
                int g = j, m = k, file = MsBtlListCDpos(i, &g, &m);
                int resolved = MsFldGetScene(label, 0, 0, 0) == &group->members[k];

                ffxLog("disc battle %u file %d slot %d %d %d resolved %d", label, file, i, j, k, resolved);
            }
        }
    }
}

extern int g_YiLoadedObjGroup, g_YiLoadedObjFile;
int TkGetNowEventJumpId(void);
int TkGetNowEventJumpMapNo(void);

/* Run on the game thread. A synchronous map load needs other threads and
 * vertical blanks to complete the read. */
void ffxSceneTest(void)
{
    const char *spec = ffxOptions.probe;
    char *end;
    const char *colon;
    unsigned long id;
    int field, group, member;

    static int started, ready, target, file;

    if (ffxVsyncCount < ffxOptions.probeAt)
        return;
    if (ready) {
        static int previousMask, previousPlayer = -1;
        int mask = g_TkMenuMainActiveMask;
        int player = (mask & (1 << TK_MENU_ABILITY_MAP)) && lpamng ? lpamng->currentPlayer : -1;

        if (previousMask != mask || previousPlayer != player) {
            int a, b, c;
            MsGetSavePartyMember(&a, &b, &c);
            ffxLog("probe menu %x grid %d scenario %d party %d %d %d", mask, player, AtelGetScenarioFlag(), a, b, c);
            previousMask = mask;
            previousPlayer = player;
        }
        return;
    }
    if (started) {
        int event = TkGetNowEventJumpId();
        int map = TkGetNowEventJumpMapNo();
        int loaded = g_YiLoadedObjGroup == MAPS && g_YiLoadedObjFile == map * 2 + 1;

        if (spec[0] == 'e')
            ready = event == target && g_TkSceneActive && !g_TkEventJumpRequest;
        else if (spec[0] == 'm')
            ready = map == target && loaded;
        else
            ready = MsBattleGetStatus() == 1 && btl.battleSceneFile == file;
        if (ready)
            ffxLog("probe ready %s event %d map %d loaded %d frame %u", spec, event, map, loaded, ffxFrameCount);
        return;
    }
    started = 1;
    if (!g_CdSys.groupOffsets || !btl.fields || !g_TkSceneActive || g_TkEventJumpRequest || MsBattleGetStatus())
        ffxFatal("probe requires an active field");
    if (!strcmp(spec, "list")) {
        inventory();
        return;
    }
    colon = strchr(spec, ':');
    if (!colon || !colon[1])
        ffxFatal("invalid probe %s", spec);
    id = strtoul(colon + 1, &end, 0);
    if (*end || id > 0xffffffffu)
        ffxFatal("invalid probe number %s", spec);
    target = (int)id;
    ffxLog("probe start %s frame %u", spec, ffxFrameCount);
    if (ffxOptions.probeParty) {
        MsDebugFullMember();
        MsSetSavePartyMember(0, 1, 2);
    }
    if (ffxOptions.probeMax) {
        MsDebugFullStats();
        MsDebugFullSummon();
        MsDebugFullCommand();
        MsDebugFullItem();
        MsDebugFullGill();
    }
    if (!strncmp(spec, "event:", 6) && id < 65536 && present(EVENTS, id * 18)) {
        AtelSetEventJumpNoFade(id, 0);
    } else if (!strncmp(spec, "map:", 4) && id && id < 65536 && present(MAPS, id * 2 + 1)) {
        AtelMapLoad(id);
    } else if (!strcmp(spec, "battle:1") && present(BATTLES, 1)) {
        /* The startup scene of field zero has no script label. */
        file = 1;
        MsBattleExe(0, 0, 0, 1);
    } else if (!strncmp(spec, "battle:", 7) && MsFldGetScene(id, &field, &group, &member) &&
               present(BATTLES, MsBtlListCDpos(field, &group, &member))) {
        file = MsBtlListCDpos(field, &group, &member);
        MsBattleLabelExe(id, 1, 0);
    } else {
        ffxFatal("unknown probe or missing file for %s", spec);
    }
}
