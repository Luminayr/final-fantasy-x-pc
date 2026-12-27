/* Runtime Quality-of-Life features, optional original bugfixes, cutscene skip, autosave, and Thunder Plains HUD state. */
#include "ffx_features.h"
#include "platform.h"
#include "host.h"
#include "common.h"
#include "game_libc.h"
#include "ffx/funcs_menu.h"
#include "game_libc_end.h"
#include <stdio.h>
#include <string.h>

FfxFeatures ffxFeatures;
unsigned int ffxCliFeatureMask;

volatile int ffxCutsceneSkipActive;
volatile int ffxInThunderPlains;
volatile int ffxLightningTotal;
volatile int ffxLightningBest;

/* Packed save helper from src/game/menu/tk/tk_23CBD0.c */
int MenuSave_PackSave(SaveFile *file, SaveData *src, int slot);

void ffxFeaturesSetBugfixes(int on)
{
    int v = on ? 1 : 0;

    ffxFeatures.bugfixes = v;
    ffxFeatures.fixBlastPunch = v;
    ffxFeatures.fixDeltaAttack = v;
    ffxFeatures.fixOpuVran = v;
    ffxFeatures.fixMoviePack = v;
    ffxFeatures.fixUnderwaterSfx = v;
    ffxFeatures.fixMiscBugs = v;
    ffxFeatures.fixWidescreenChr = v;
    ffxFeatures.fixFpuClamp = v;
}

int ffxFeaturesParseEncounters(const char *text)
{
    if (!strcmp(text, "normal")) {
        return FFX_ENCOUNTERS_NORMAL;
    }
    if (!strcmp(text, "none") || !strcmp(text, "off")) {
        return FFX_ENCOUNTERS_NONE;
    }
    if (!strcmp(text, "more") || !strcmp(text, "high") || !strcmp(text, "3x")) {
        return FFX_ENCOUNTERS_MORE;
    }
    return -1;
}

void ffxCutsceneSkipToggle(void)
{
    if (!ffxFeatures.cutsceneSkip) {
        ffxCutsceneSkipActive = 0;
        return;
    }
    ffxCutsceneSkipActive = !ffxCutsceneSkipActive;
    ffxLog("cutscene skip: %s", ffxCutsceneSkipActive ? "active" : "stopped");
}

void ffxCutsceneSkipStop(void)
{
    if (ffxCutsceneSkipActive) {
        ffxCutsceneSkipActive = 0;
        ffxLog("cutscene skip: stopped");
    }
}

void ffxCutsceneSkipUpdate(int inBattle, int inMenu, int playerControlled)
{
    if (!ffxFeatures.cutsceneSkip) {
        ffxCutsceneSkipActive = 0;
        return;
    }
    if (ffxCutsceneSkipActive && (inBattle || inMenu || playerControlled)) {
        ffxCutsceneSkipActive = 0;
        ffxLog("cutscene skip: finished");
    }
}

/* Write an atomic backup save into <card>/autosave.bin on major map/event transitions.
 * Kept separate from PS2 save slots so user saves are never overwritten. */
void ffxAutosaveUpdate(int eventId, int mapId, int inBattle, int inMovie, int inMenu)
{
    static int lastEvent = -1, lastMap = -1;
    static SaveFile packed;
    SaveData *save;
    char tmpPath[1088], finalPath[1088];
    FILE *f;
    size_t written;

    if (!ffxFeatures.autosave || !ffxOptions.card) {
        return;
    }
    /* Ignore title/boot screens (event 0/23), battles, movies, and menus. */
    if (eventId <= 0 || eventId == 23 || mapId <= 0 || inBattle || inMovie || inMenu) {
        return;
    }
    if (eventId == lastEvent && mapId == lastMap) {
        return;
    }
    save = TkGetSaveEventAddress();
    if (!save || save->playSeconds <= 0) {
        return;
    }
    lastEvent = eventId;
    lastMap = mapId;
    if ((size_t)snprintf(finalPath, sizeof(finalPath), "%s/autosave.bin", ffxOptions.card) >= sizeof(finalPath) ||
        (size_t)snprintf(tmpPath, sizeof(tmpPath), "%s/autosave.bin.tmp", ffxOptions.card) >= sizeof(tmpPath)) {
        return;
    }
    MenuSave_PackSave(&packed, save, 99);
    f = fopen(tmpPath, "wb");
    if (!f) {
        return;
    }
    written = fwrite(&packed, 1, sizeof(packed), f);
    if (fclose(f) == 0 && written == sizeof(packed) && rename(tmpPath, finalPath) == 0) {
        ffxLog("autosave: event %d, map %d -> %s", eventId, mapId, finalPath);
    } else {
        hostRemove(tmpPath);
    }
}

/* Thunder Plains outdoor lightning maps: 140 (South) and 162 (North).
 * ATEL save variables at eventVars.bytes[0x160..0x163] hold total and best consecutive dodges. */
void ffxLightningUpdate(int mapId)
{
    const SaveData *save;
    int inPlains = (mapId == 140 || mapId == 162);

    ffxInThunderPlains = inPlains;
    if (!ffxFeatures.lightningHud || !inPlains) {
        return;
    }
    save = TkGetSaveEventAddress();
    if (!save) {
        return;
    }
    ffxLightningTotal = (int)(save->eventVars.bytes[0x160] | ((unsigned int)save->eventVars.bytes[0x161] << 8));
    ffxLightningBest = (int)(save->eventVars.bytes[0x162] | ((unsigned int)save->eventVars.bytes[0x163] << 8));
}
