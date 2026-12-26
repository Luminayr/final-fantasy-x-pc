/* tu_237 0x20ec90-0x210340: medium; ~Tk (config/tu_map.tsv) */
/* Player for the 2D layout scenes of the menus. A scene is a group of tracks with small command lists: wait, loop and
 * draw a rectangle, line, shape or animation, blended between two keys in place, size and colour. There are 3 data
 * banks (system, menu, battle), loaded by to_209460.c. to_20D058.c starts, stops and draws the scenes by name;
 * to_20DFC8.c reads named layout values (positions, rectangles, colours) from the same banks. */
#include "common.h"
#include "ffx/menu_queue.h"
#include "ffx/menu_to_ext.h"
#include "ffx/menu_caption.h"
#include "ffx/menu_track.h"
#include "ffx/menu_popup.h"
#include "ffx/battle_menu_ext.h"

/* Commands of a track; the primitives 4 to 7 and 10 are the kinds of UiPrim.flags. */
enum {
    TRACK_END,
    TRACK_NOP,
    TRACK_WAIT_TRACK, /* until the track with this id has ended */
    TRACK_DELAY,
    TRACK_RECT,
    TRACK_LINE,
    TRACK_LAYOUT,
    TRACK_MESSAGE, /* only a test text */
    TRACK_LOOP, /* back to the loop start, as many times as its argument says */
    TRACK_LOOP_START,
    TRACK_FUNCTION
};

enum { SCENE_LAYER_COUNT = 16, SCENE_BANK_MAX = 8 }; /* only the first three banks are used */

#define TRACK_LOOP_FOREVER 0x800 /* in the TRACK_LOOP command */

/* MenuScene.groupAndFlags and MenuTrack.idAndFlags */
#define SCENE_STARTED 0x80000000
#define SCENE_RUNNING 0x40000000
#define SCENE_OFFSET_MASK 0x3FFFFFFF

MenuSceneBank *TkMenuGetSceneDataAdrs(int bank)
{
    return g_TkMenuSceneBankTable[bank];
}

void TkMenuSetSceneDataAdrs(int bank, void *data)
{
    g_TkMenuSceneBankTable[bank] = data;
}

MenuScene *TkMenuGetSceneRecord(int bank, int handle)
{
    MenuSceneBank *data;

    if (handle != 0) {
        data = TkMenuGetSceneDataAdrs(bank);
        if (data != 0) {
            return MENU_SCENE(data, handle);
        }
    }
    return 0;
}

MenuScene *MenuScene_ResetGroup(int bank, int handle, int start)
{
    MenuScene *scene = TkMenuGetSceneRecord(bank, handle);
    MenuTrackGroup *group;
    MenuTrack *track;
    int count;

    if (scene != 0) {
        scene->groupAndFlags &= SCENE_OFFSET_MASK;
        group = (MenuTrackGroup *)((u8 *)TkMenuGetSceneDataAdrs(bank) + (scene->groupAndFlags & SCENE_OFFSET_MASK));
        for (count = group->count, track = group->tracks; count > 0; count--, track++) {
            if (!start) {
                track->idAndFlags &= SCENE_OFFSET_MASK;
            } else {
                track->idAndFlags |= SCENE_STARTED;
            }
            track->position = 0;
            track->previousPosition = 0;
            track->waitTrack = -1;
            track->remainingFrames = 0;
            track->loopStart = 0;
            track->loopCount = 0;
        }
    }
    return scene;
}

void TkMenuStartScene(int bank, int handle)
{
    MenuScene *scene = MenuScene_ResetGroup(bank, handle, 1);

    if (scene != 0) {
        scene->groupAndFlags |= SCENE_STARTED | SCENE_RUNNING;
    }
}

void TkMenuStopScene(int bank, int handle)
{
    MenuScene *scene = MenuScene_ResetGroup(bank, handle, 0);

    if (scene != 0) {
        scene->groupAndFlags &= SCENE_OFFSET_MASK;
    }
}

MenuScene *TkMenuIsStartScene(int bank, int handle)
{
    MenuScene *scene = TkMenuGetSceneRecord(bank, handle);

    if (scene && (scene->groupAndFlags & SCENE_STARTED)) {
        return scene;
    }
    return 0;
}

MenuScene *TkMenuIsTermScene(int bank, int handle)
{
    MenuScene *scene = TkMenuGetSceneRecord(bank, handle);

    if (scene && !(scene->groupAndFlags & SCENE_RUNNING)) {
        return scene;
    }
    return 0;
}

void MenuScene_KeyLerp(u16 flags, UiKey *from, UiKey *to, float ratio)
{
    int kind;
    u32 col0;
    u32 col1;
    int x;
    int y;
    UiRectPrim rect;
    UiLinePrim line;
    UiLayoutPrim layoutPrim;
    UiMessagePrim mes;
    UiFunctionPrim func;

    kind = flags;
    kind &= UI_PRIM_KIND;
    switch (kind) {
    case TRACK_END:
    case TRACK_NOP:
    case TRACK_WAIT_TRACK:
    case TRACK_DELAY:
    case TRACK_LOOP:
    case TRACK_LOOP_START:
        return;
    }
    if (from == to) {
        col0 = from->prim.col0;
        col1 = from->prim.col1;
    } else {
        u32 fromCol0 = from->prim.col0;
        u32 toCol0 = to->prim.col0;
        u32 fromCol1, toCol1;
        int red = fromCol0 & 0xFF;
        int green = (fromCol0 >> 8) & 0xFF;
        int blue = (fromCol0 >> 16) & 0xFF;
        int alpha = fromCol0 >> 24;
        int toRed = toCol0 & 0xFF;
        int toGreen = (toCol0 >> 8) & 0xFF;
        int toBlue = (toCol0 >> 16) & 0xFF;
        int toAlpha = toCol0 >> 24;

        if (toRed != red) {
            red = (int)(toRed * (1.0f - ratio) + red * ratio);
        }
        if (toGreen != green) {
            green = (int)(toGreen * (1.0f - ratio) + green * ratio);
        }
        if (toBlue != blue) {
            blue = (int)(toBlue * (1.0f - ratio) + blue * ratio);
        }
        if (toAlpha != alpha) {
            alpha = (int)(toAlpha * (1.0f - ratio) + alpha * ratio);
        }
        col0 = red | (green << 8) | (blue << 16) | (alpha << 24);
        fromCol1 = from->prim.col1;
        toCol1 = to->prim.col1;
        red = fromCol1 & 0xFF;
        green = (fromCol1 >> 8) & 0xFF;
        blue = (fromCol1 >> 16) & 0xFF;
        alpha = fromCol1 >> 24;
        toRed = toCol1 & 0xFF;
        toGreen = (toCol1 >> 8) & 0xFF;
        toBlue = (toCol1 >> 16) & 0xFF;
        toAlpha = toCol1 >> 24;
        if (toRed != red) {
            red = (int)(toRed * (1.0f - ratio) + red * ratio);
        }
        if (toGreen != green) {
            green = (int)(toGreen * (1.0f - ratio) + green * ratio);
        }
        if (toBlue != blue) {
            blue = (int)(toBlue * (1.0f - ratio) + blue * ratio);
        }
        if (toAlpha != alpha) {
            alpha = (int)(toAlpha * (1.0f - ratio) + alpha * ratio);
        }
        col1 = red | (green << 8) | (blue << 16) | (alpha << 24);
    }
    x = UI_LERP(from->prim.x, to->prim.x, ratio);
    y = UI_LERP(from->prim.y, to->prim.y, ratio);
    if (flags & UI_PRIM_SCREEN) {
        x += g_TkMenuSceneOffsetX;
        y += g_TkMenuSceneOffsetY;
    }
    switch (kind) {
    case TRACK_RECT: {
        int w = UI_LERP(from->rect.w, to->rect.w, ratio);
        int h = UI_LERP(from->rect.h, to->rect.h, ratio);

        rect.col0 = col0;
        rect.col1 = col1;
        rect.x = x;
        rect.y = y;
        rect.w = w;
        rect.h = h;
        TOSeqDrawRect(&rect);
        break;
    }
    case TRACK_LINE: {
        int x2 = UI_LERP(from->line.x2, to->line.x2, ratio);
        int y2 = UI_LERP(from->line.y2, to->line.y2, ratio);

        if (flags & UI_PRIM_SCREEN) {
            x2 += g_TkMenuSceneOffsetX;
            y2 += g_TkMenuSceneOffsetY;
        }
        line.col0 = col0;
        line.col1 = col1;
        line.x = x;
        line.y = y;
        line.x2 = x2;
        line.y2 = y2;
        TOMkpUiPrimLine(&line);
        break;
    }
    case TRACK_LAYOUT: {
        int toLayout = to->layout.layout;
        int fromLayout = from->layout.layout;
        int layout;
        int scaleX;
        int scaleY;

        if (toLayout == fromLayout) {
            layout = fromLayout;
        } else {
            layout = (int)(toLayout * (1.0f - ratio) + fromLayout * ratio);
        }
        scaleX = UI_LERP(from->layout.scaleX, to->layout.scaleX, ratio);
        scaleY = UI_LERP(from->layout.scaleY, to->layout.scaleY, ratio);

        layoutPrim.col0 = col0;
        layoutPrim.col1 = col1;
        layoutPrim.x = x;
        layoutPrim.y = y;
        layoutPrim.scaleX = scaleX;
        layoutPrim.scaleY = scaleY;
        layoutPrim.layout = layout;
        TOMakePktSeqPrimLayout(&layoutPrim);
        break;
    }
    case TRACK_MESSAGE: {
        int p10 = UI_LERP(from->message.p10, to->message.p10, ratio);
        int p12 = UI_LERP(from->message.p12, to->message.p12, ratio);
        int p14 = UI_LERP(from->message.p14, to->message.p14, ratio);

        mes.col0 = col0;
        mes.col1 = col1;
        mes.x = x;
        mes.y = y;
        mes.p10 = p10;
        mes.p12 = p12;
        mes.p14 = p14;
        TOMakePktSeqPrimMes(&mes);
        break;
    }
    case TRACK_FUNCTION: {
        int p14 = UI_LERP(from->function.p14, to->function.p14, ratio);
        int p16 = UI_LERP(from->function.p16, to->function.p16, ratio);
        int p18 = UI_LERP(from->function.p18, to->function.p18, ratio);
        int p10 = UI_LERP(from->function.p10, to->function.p10, ratio);
        int p12 = UI_LERP(from->function.p12, to->function.p12, ratio);
        int chr = UI_LERP(from->function.chr, to->function.chr, ratio);
        int p1E = UI_LERP(from->function.p1E, to->function.p1E, ratio);

        func.col0 = col0;
        func.col1 = col1;
        func.x = x;
        func.y = y;
        func.p10 = p10;
        func.p12 = p12;
        func.p14 = p14;
        func.p16 = p16;
        func.p18 = p18;
        func.chr = chr;
        func.p1E = p1E;
        TOMakePktSeqPrimFunc(&func);
        break;
    }
    }
}

/* Weight of the old key: 1 at the start of the blend, 0 at the end. */
float MenuScene_KeyEase(u16 mode, int remaining, int duration)
{
    float ratio = (float)remaining / (float)duration;

    if (duration) {
        switch (mode & UI_PRIM_EASE) {
        case UI_EASE_LINEAR:
            break;
        case UI_EASE_LATE:
            ratio = 1.0f - ratio;
            ratio = ratio * ratio;
            ratio = 1.0f - ratio;
            break;
        case UI_EASE_EARLY:
            ratio = ratio * ratio;
            break;
        case UI_EASE_COSINE:
            ratio = 1.0f - ratio;
            ratio *= 3.14159265358979323846f;
            if (ratio > 3.14159265358979323846f) {
                ratio = 3.14159265358979323846f;
            }
            if (ratio < 0.0f) {
                ratio = 0.0f;
            }
            ratio = cosf(ratio) + 1.0f;
            ratio *= 0.5f;
            break;
        }
    } else {
        ratio = 1.0f;
    }
    return ratio;
}

void MenuScene_KeyPick(u16 *code, MenuTrack *track, int remaining, int duration)
{
    UiKey *cur = (UiKey *)&code[track->position]; /* DEBT(CAST): primitives are stored inline in the command stream */
    UiKey *prev = (UiKey *)&code[track->previousPosition];
    u16 curFlags = cur->prim.flags;
    u16 prevFlags = prev->prim.flags;
    float ratio;

    if (track->duration < 0) {
        MenuScene_KeyLerp(prevFlags, prev, prev, 0.0f);
        return;
    }
    if (remaining == 0) {
        MenuScene_KeyLerp(curFlags, cur, cur, 0.0f);
        return;
    }
    if (remaining == duration) {
        MenuScene_KeyLerp(prevFlags, prev, prev, 0.0f);
        return;
    }
    ratio = MenuScene_KeyEase(prevFlags, remaining, duration);
    if ((curFlags & UI_PRIM_KIND) == (prevFlags & UI_PRIM_KIND)) {
        MenuScene_KeyLerp(curFlags, prev, cur, ratio);
        return;
    }
    if (ratio >= 0.5f) {
        MenuScene_KeyLerp(prevFlags, prev, prev, 0.0f);
        return;
    }
    MenuScene_KeyLerp(curFlags, cur, cur, 0.0f);
}

u16 *MenuScene_TrackAdvance(u16 *pc, MenuTrack *track, int op, int savePrevious)
{
    u16 *next = pc + g_TkMenuSceneOpLengthTable[op];

    if (savePrevious) {
        track->previousPosition = track->position;
    }
    track->position += g_TkMenuSceneOpLengthTable[op];
    return next;
}

u16 *MenuScene_TrackJump(u16 *pc, MenuTrack *track, u8 *root, int position, s32 *commands, int savePrevious)
{
    if (savePrevious) {
        track->previousPosition = track->position;
    }
    track->position = position;
    return (u16 *)(root + commands[track->idAndFlags & 0x3FFFFFFF]) + position;
}

int MenuScene_TrackStep(u8 *root, MenuTrackGroup *group, MenuTrack *track, s32 *commands)
{
    int running = 1;
    int loop = 1;
    u16 *code = (u16 *)(root + commands[track->idAndFlags & 0x3FFFFFFF]);
    u16 *pc = code + track->position;

    if (track->remainingFrames != 0) {
        track->remainingFrames--;
        MenuScene_KeyPick(code, track, track->remainingFrames, track->duration);
    } else {
        do {
            u16 op = *pc;
            int kind = op & UI_PRIM_KIND;

            switch (kind) {
            case TRACK_WAIT_TRACK:
                track->duration = -1;
                track->remainingFrames = 0;
                if (track->waitTrack < 0) {
                    u32 count = group->count;
                    MenuTrack *other = group->tracks;
                    u16 id = pc[1];
                    u32 i;

                    for (i = 0; i < count; i++, other++) {
                        if (id == (other->idAndFlags & SCENE_OFFSET_MASK)) {
                            track->waitTrack = i;
                            break;
                        }
                    }
                }
                if (track->waitTrack >= 0 && (group->tracks + track->waitTrack)->idAndFlags < 0) {
                    loop = 0;
                } else {
                    track->duration = 0;
                    track->waitTrack = -1;
                    pc = MenuScene_TrackAdvance(pc, track, kind, 0);
                }
                break;
            case TRACK_DELAY: {
                u16 duration = pc[1];

                track->duration = -1;
                track->remainingFrames = duration;
                if (duration != 0) {
                    track->remainingFrames = duration - 1;
                    loop = 0;
                }
                pc = MenuScene_TrackAdvance(pc, track, kind, 1);
                break;
            }
            case TRACK_RECT:
            case TRACK_LINE:
            case TRACK_LAYOUT:
            case TRACK_MESSAGE:
            case TRACK_FUNCTION: {
                u16 duration = pc[1];

                pc = MenuScene_TrackAdvance(pc, track, kind, 1);
                track->remainingFrames = duration;
                track->duration = duration;
                if (duration != 0) {
                    track->remainingFrames = duration - 1;
                    loop = 0;
                }
                break;
            }
            case TRACK_LOOP:
                if (op & TRACK_LOOP_FOREVER) {
                    track->loopCount = 1;
                } else if (track->loopCount <= 0) {
                    track->loopCount = pc[1];
                } else {
                    track->loopCount--;
                }
                if (track->loopCount > 0) {
                    pc = MenuScene_TrackJump(pc, track, root, track->loopStart, commands, 0);
                } else {
                    pc = MenuScene_TrackAdvance(pc, track, kind, 0);
                    track->loopCount = 0;
                }
                break;
            case TRACK_LOOP_START:
                pc = MenuScene_TrackAdvance(pc, track, kind, 0);
                track->loopStart = track->position;
                break;
            case TRACK_NOP:
                pc = MenuScene_TrackAdvance(pc, track, kind, 1);
                break;
            case TRACK_END:
                track->idAndFlags &= SCENE_OFFSET_MASK;
                track->duration = -1;
                track->remainingFrames = 0;
                running = 0;
                loop = 0;
                break;
            }
        } while (loop != 0);
        MenuScene_KeyPick(code, track, track->remainingFrames, track->duration);
    }
    return running;
}

int TkMenuExecScene(int bank, int handle)
{
    MenuScene *scene = TkMenuIsStartScene(bank, handle);
    MenuSceneBank *root;
    s32 *commands;
    MenuTrackGroup *group;
    MenuTrack *track;
    int count;
    int running;

    if (scene == 0) {
        return 0;
    }
    running = 0;
    g_TkMenuSceneOffsetX = scene->x;
    g_TkMenuSceneOffsetY = scene->y;
    root = TkMenuGetSceneDataAdrs(bank);
    commands = (s32 *)((u8 *)root + root->commandTable);
    group = (MenuTrackGroup *)((u8 *)root + (scene->groupAndFlags & SCENE_OFFSET_MASK));
    for (count = group->count, track = group->tracks; count > 0; count--, track++) {
        running |= MenuScene_TrackStep((u8 *)root, group, track, commands);
    }
    if (running == 0) {
        scene->groupAndFlags &= ~SCENE_RUNNING;
    }
    return running;
}

void TkMenuExecLayer(int bank, int layer)
{
    MenuSceneBank *root;
    s32 *handles;
    s32 count;

    layer = layer < 0 ? 0 : (layer < SCENE_LAYER_COUNT ? layer : SCENE_LAYER_COUNT - 1);
    root = TkMenuGetSceneDataAdrs(bank);
    if (root == 0 || root->layers[layer] == 0) {
        return;
    }
    handles = (s32 *)((u8 *)root + root->layers[layer]);
    for (count = *handles++; count != 0; count--) {
        TkMenuExecScene(bank, *handles++);
    }
}

void TOMenuExecLayerHandle(int bank, int layer, int handle)
{
    MenuSceneBank *root;
    s32 *handles;
    s32 count;

    layer = layer < 0 ? 0 : (layer < SCENE_LAYER_COUNT ? layer : SCENE_LAYER_COUNT - 1);
    root = TkMenuGetSceneDataAdrs(bank);
    if (root == 0 || root->layers[layer] == 0) {
        return;
    }
    handles = (s32 *)((u8 *)root + root->layers[layer]);
    for (count = *handles++; count != 0; count--) {
        if (handle == *handles++) {
            TkMenuExecScene(bank, handle);
        }
    }
}

int TkMenuGetSceneOffsetX(int bank, int handle)
{
    MenuSceneBank *data;

    if (handle == 0) {
        return 0;
    }
    data = TkMenuGetSceneDataAdrs(bank);
    if (data == 0) {
        return 0;
    }
    return MENU_SCENE(data, handle)->x;
}

int TkMenuGetSceneOffsetY(int bank, int handle)
{
    MenuSceneBank *data;

    if (handle == 0) {
        return 0;
    }
    data = TkMenuGetSceneDataAdrs(bank);
    if (data == 0) {
        return 0;
    }
    return MENU_SCENE(data, handle)->y;
}

void TkMenuSetSceneOffset(int bank, int handle, int x, int y)
{
    MenuSceneBank *data;
    MenuScene *scene;

    if (handle != 0) {
        data = TkMenuGetSceneDataAdrs(bank);
        if (data != 0) {
            scene = MENU_SCENE(data, handle);
            scene->x = x;
            scene->y = y;
        }
    }
}

int TkMenuGetSceneHandle(int bank, const char *name)
{
    MenuSceneBank *root;
    const u8 *s;
    u8 ch;
    u32 hash;
    s32 *bucket;
    int count;

    bank = bank < 0 ? 0 : (bank < SCENE_BANK_MAX ? bank : SCENE_BANK_MAX - 1);
    root = TkMenuGetSceneDataAdrs(bank);
    if (root == 0) {
        return 0;
    }
    hash = 0;
    s = (const u8 *)name;
    while ((ch = *s++) != 0) {
        hash ^= ch;
    }
    bucket = (s32 *)(sptr)root->sceneBuckets[hash & 0xF];
    if (bucket != 0) {
        bucket = (s32 *)((u8 *)bucket + (uptr)root);
        for (count = *bucket++; count != 0; count--, bucket += sizeof(MenuScene) / sizeof(*bucket)) {
            MenuScene *scene = (MenuScene *)bucket;
            if (strcmp((u8 *)root + scene->nameOffset, name) == 0) {
                return (u8 *)scene - (u8 *)root;
            }
        }
    }
    return 0;
}

u32 TkMenuGetParam(int bank, int handle)
{
    MenuScene *scene;

    if (handle < 0) {
        return 0;
    }
    scene = (MenuScene *)TkMenuGetSceneDataAdrs(bank);
    if (scene == 0) {
        return 0;
    }
    scene = MENU_SCENE(scene, handle);
    return scene->groupAndFlags;
}

int TkMenuGetParamOffset(int bank, int handle, int index)
{
    MenuParameter *param;
    int value;

    if (handle < 0) {
        return 0;
    }
    param = (MenuParameter *)TkMenuGetSceneDataAdrs(bank);
    if (param == 0) {
        value = 0;
    } else {
        param = (MenuParameter *)((u8 *)param + handle);
        value = ((u32 *)(param + 1))[index]; /* the values follow the record */
    }
    return value;
}

int TkMenuGetParamHandle(int bank, const char *name)
{
    MenuSceneBank *root;
    const u8 *s;
    u8 ch;
    u32 hash;
    u32 *bucket;
    int count;
    u32 nameAndCount;
    int step;

    bank = bank < 0 ? 0 : (bank < SCENE_BANK_MAX ? bank : SCENE_BANK_MAX - 1);
    root = TkMenuGetSceneDataAdrs(bank);
    if (root == 0) {
        return 0;
    }
    hash = 0;
    s = (const u8 *)name;
    while ((ch = *s++) != 0) {
        hash ^= ch;
    }
    bucket = (u32 *)(sptr)root->parameterBuckets[hash & 0xF];
    if (bucket != 0) {
        bucket = (u32 *)((u8 *)bucket + (uptr)root);
        for (count = *bucket++; count != 0; count--) {
            nameAndCount = ((MenuParameter *)bucket)->nameAndCount;
            if (strcmp((u8 *)root + (nameAndCount & 0xFFFFFF), name) == 0) {
                return (u8 *)bucket - (u8 *)root;
            }
            step = (nameAndCount >> 24) + 1;
            bucket += step;
        }
    }
    return 0;
}

void TkMenuInitSeq(void)
{
    int bank;

    for (bank = 0; bank < SCENE_BANK_MAX; bank++) {
        TkMenuSetSceneDataAdrs(bank, 0);
    }
}
