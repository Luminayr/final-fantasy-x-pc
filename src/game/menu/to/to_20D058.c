/* tu_233 0x20d058-0x20dfc8: low; ~TOSetEnvMovieMessage (config/tu_map.tsv) */
/* Two parts. The first draws the subtitles over a movie when the subtitle option is on: it borrows work memory of the
 * movie player, draws message window 0 and restores the screen settings at the end; called by the files in movie/ and
 * by sg_11A538.c.
 * The second runs the 2D animation scenes of the menu and battle windows: eight slots in each of three groups, where
 * scenes are started and stopped by name, updated and drawn through the scene player in tk_20EC90.c. */
#include "common.h"
#include "ffx/gs_psm.h"
#include "ffx/menu_queue.h"
#include "ffx/menu_to_ext.h"
#include "ffx/menu_caption.h"
#include "ffx/menu_panel.h"
#include "ffx/menu_track.h"
#include "ffx/menu_layout.h"
#include "ffx/menu_popup.h"
#include "ffx/menu_screens.h"

/* The subtitles are drawn into a picture of their own, which is then laid over the lower edge of the movie. What was in that part of the
 * video memory is kept in g_TOMovieMsgImageBuf. In display mode 6 they are drawn into the frame at once. */
enum { MOVIE_MESSAGE_VRAM = 0x2100, MOVIE_MESSAGE_H = 128, MOVIE_SCREEN_W = 640, MOVIE_IMAGE_BUF_SIZE = 0x20000, MOVIE_PKT_BUF_SIZE = 0x40000 };
enum { DISP_MODE_DIRECT = 6 }; /* Sg_GetDispMode; named after what is done with the subtitles */

void TOSetEnvMovieMessage(void)
{
    GsPmode pmode;

    if (Sg_GetDispMode()) {
        pmode.word = 0x42; /* en2 and amod */
        pmode.bits.alp = 0;
        GS_PMODE = pmode.word;
    }
}

void TOInitMovieMessage(int movieWidth, int movieHeight)
{
    if ((MsGetSaveMenu()->options.flags >> SAVE_OPTION_SUBTITLE) & 1) {
        g_TOMovieMessageEnable = 1;
        if (Sg_GetDispMode()) {
            g_TOMovieMsgWorkBase = MovieGetMsgWorkBase();
            g_TOMovieMsgWorkSize = MovieGetMsgWorkSize();
            g_TOMovieMsgImageBuf = (void *)g_TOMovieMsgWorkBase;
            g_TOMovieMsgImageBufSize = MOVIE_IMAGE_BUF_SIZE;
            g_TOMovieMsgPktBufSize = MOVIE_PKT_BUF_SIZE;
            g_TOMovieMsgPktBuf = g_TOMovieMsgWorkBase + MOVIE_IMAGE_BUF_SIZE;
            if (Sg_GetDispMode() != DISP_MODE_DIRECT) {
                g_TOMovieMessageFlagB = 1;
                TOTransImageLH(g_TOMovieMsgImageBuf, MOVIE_MESSAGE_VRAM, SCE_GS_PSMT8H, 0, 0, MENU_SCREEN_W, MOVIE_MESSAGE_H);
                g_TOMovieMessageFlagC = 1;
                TOSetMessageWindowMode(MESSAGE_WINDOW_MODE_MOVIE);
                g_TOMovieMessageX = movieWidth;
                g_TOMovieMessageY = movieHeight;
            }
        }
    }
}

void TODrawMovieMessage(void)
{
    s32 unused[4]; /* DEBT(PADDING): the original frame has 16 unused bytes here */
    s32 frameCount;
    SgDBuffDc *buffers;

    Sg_GetDBuffDC(&frameCount);
    if (Sg_GetDispMode() != 0) {
        TODapsDraw();
    }
    if (g_TOMovieMessageEnable != 0 && ((MsGetSaveMenu()->options.flags >> SAVE_OPTION_SUBTITLE) & 1) && Sg_GetDispMode() != 0) {
        TOTransTexture();
        buffers = Sg_GetDBuffDC(&frameCount);
        TOSetPktBuffAdrs(g_TOMovieMsgPktBuf, g_TOMovieMsgPktBufSize, (g_TOMovieMsgPktBufSize / 4) * 3);
        TOOpenPktbuff();
        if (Sg_GetDispMode() == DISP_MODE_DIRECT) {
            TOMakePktScissor(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
        } else {
            TOMakePktFrame(MOVIE_MESSAGE_VRAM / 32, MENU_SCREEN_W / 64, SCE_GS_PSMCT32, 0);
            TOMakePktXYOffset(MENU_ORIGIN_X * 16, MENU_ORIGIN_Y * 16);
            TOMakePktScissor(0, 0, MENU_SCREEN_W - 1, MOVIE_MESSAGE_H - 1);
            TOMakePktDirectBoxXYWH(0, 0, MENU_SCREEN_W, MOVIE_MESSAGE_H, 0, 0, 0, 0);
        }
        TOBtlInitGS();
        TODrawWindow(0);
        TODrawMessage(0);
        TOClosePktbuff();
        TODrawKick();
        if (Sg_GetDispMode() != 0 && Sg_GetDispMode() != DISP_MODE_DIRECT) {
            TOOpenPktbuff();
            if ((frameCount & 1) == 0) {
                TOMakePktFrame(buffers->page[0].draw[0].bits.frame.FBP, buffers->page[0].draw[0].bits.frame.FBW, buffers->page[0].draw[0].bits.frame.PSM, buffers->page[0].draw[0].bits.frame.FBMSK);
            } else {
                TOMakePktFrame(buffers->page[1].draw[0].bits.frame.FBP, buffers->page[1].draw[0].bits.frame.FBW, buffers->page[1].draw[0].bits.frame.PSM, buffers->page[1].draw[0].bits.frame.FBMSK);
            }
            TOMakePktXYOffset(MENU_ORIGIN_X * 16, MENU_ORIGIN_Y * 16);
            TOMakePktScissor(0, 0, MOVIE_SCREEN_W - 1, MENU_SCREEN_H - 1);
            TOMkpMovieMessageImage(MOVIE_MESSAGE_VRAM, 0, MENU_SCREEN_H - MOVIE_MESSAGE_H, MOVIE_SCREEN_W, MOVIE_MESSAGE_H);
            if ((frameCount & 1) == 0) {
                TOMakePktXYOffset(buffers->page[0].draw[0].bits.xyoffset.OFX, buffers->page[0].draw[0].bits.xyoffset.OFY);
            } else {
                TOMakePktXYOffset(buffers->page[1].draw[0].bits.xyoffset.OFX, buffers->page[1].draw[0].bits.xyoffset.OFY);
            }
            TOClosePktbuff();
            TODrawKick();
        }
        toPad.scanRequest = 1;
    }
}

/* PMODE as bit fields of a word: with the byte fields of GsPmode the code differs. */
typedef struct {
    unsigned EN1 : 1;
    unsigned EN2 : 1;
    unsigned CRTMD : 3;
    unsigned MMOD : 1;
    unsigned AMOD : 1;
    unsigned SLBG : 1;
    unsigned ALP : 8;
    unsigned pad0 : 16;
    unsigned int pad1;
} ToGsPmode;

void TOMovieMessageEnd(void)
{
    ToGsPmode pmode;

    TOClearMessageSlot(0);
    g_TOMovieMessageEnable = 0;
    if (g_TOMovieMessageFlagB != 0) {
        pmode.EN1 = 0;
        pmode.EN2 = 1;
        pmode.MMOD = 0;
        pmode.AMOD = 1;
        pmode.SLBG = 0;
        pmode.ALP = 0x80;
        GS_PMODE = *(u64 *)&pmode;
        if (g_TOMovieMessageFlagC == 1) {
            TOTransImageHL(g_TOMovieMsgImageBuf, MOVIE_MESSAGE_VRAM, SCE_GS_PSMT8H, 0, 0, MENU_SCREEN_W, MOVIE_MESSAGE_H);
        }
        TOSetMessageWindowMode(MESSAGE_WINDOW_MODE_NORMAL);
        g_TOMovieMessageFlagB = 0;
        g_TOMovieMessageFlagC = 0;
    }
}

void TODebugClearPrintFlag(void)
{
    g_TODebugPrintFlag = 0;
}

int TODebugGetPadPrintFlag(void)
{
    return 0;
}

/* Starts, watches and stops the scenes of a bank, then moves the used slots to the front. */
void TOSeqCtrl(int bank)
{
    TOSeqSlot active[SEQ_SLOT_COUNT];
    int slot;
    TOSeqSlot *out;

    for (slot = 0; slot < SEQ_SLOT_COUNT; slot++) {
        switch (g_TOSeqSlots[bank][slot].state) {
        case SEQ_SLOT_START:
            TkMenuStartScene(bank, g_TOSeqSlots[bank][slot].scene);
            g_TOSeqSlots[bank][slot].state = SEQ_SLOT_RUN;
            /* fall through */
        case SEQ_SLOT_RUN:
            if (g_TOSeqSlots[bank][slot].loop == 1) {
                g_TOSeqSlots[bank][slot].state = SEQ_SLOT_LOOP;
            } else if (TkMenuIsTermScene(bank, g_TOSeqSlots[bank][slot].scene) != 0) {
                g_TOSeqSlots[bank][slot].state = SEQ_SLOT_STOP;
            }
            break;
        case SEQ_SLOT_LOOP:
            break;
        case SEQ_SLOT_STOP:
            TkMenuStopScene(bank, g_TOSeqSlots[bank][slot].scene);
            g_TOSeqSlots[bank][slot].state = SEQ_SLOT_FREE;
            break;
        }
    }
    memset(active, 0, sizeof(active));
    out = active;
    for (slot = 0; slot < SEQ_SLOT_COUNT; slot++) {
        if (g_TOSeqSlots[bank][slot].state != SEQ_SLOT_FREE) {
            *out++ = g_TOSeqSlots[bank][slot];
        }
    }
    memcpy(g_TOSeqSlots[bank], active, sizeof(active));
}

void TOSeqDraw(int bank, int layer)
{
    int slot;

    for (slot = 0; slot < SEQ_SLOT_COUNT; slot++) {
        if (g_TOSeqSlots[bank][slot].state == SEQ_SLOT_RUN || g_TOSeqSlots[bank][slot].state == SEQ_SLOT_LOOP) {
            TOMenuExecLayerHandle(bank, layer, g_TOSeqSlots[bank][slot].scene);
        }
    }
}

void TOSeqDrawLayer(int bank, int layer)
{
    TOSeqDraw(bank, layer);
}

/* Asks for a scene by name. 0: it is in a slot already, unknown, or no slot is free. */
int TOSeqStartScene(int bank, const char *name)
{
    int slot;

    for (slot = 0; slot < SEQ_SLOT_COUNT; slot++) {
        if (strcmp(name, g_TOSeqSlots[bank][slot].name) == 0) {
            return 0;
        }
    }
    for (slot = 0; slot < SEQ_SLOT_COUNT; slot++) {
        if (g_TOSeqSlots[bank][slot].state == SEQ_SLOT_FREE) {
            if ((g_TOSeqSlots[bank][slot].scene = TkMenuGetSceneHandle(bank, name)) == 0) {
                return 0;
            }
            g_TOSeqSlots[bank][slot].state = SEQ_SLOT_START;
            strcpy(g_TOSeqSlots[bank][slot].name, name);
            break;
        }
    }
    return slot != SEQ_SLOT_COUNT;
}

/* The same; TOSeqStopExecScene and TOSeqInitScene leave this one alone. */
int TOSeqStartSceneNoErase(int bank, const char *name)
{
    int slot;

    for (slot = 0; slot < SEQ_SLOT_COUNT; slot++) {
        if (strcmp(name, g_TOSeqSlots[bank][slot].name) == 0) {
            return 0;
        }
    }
    for (slot = 0; slot < SEQ_SLOT_COUNT; slot++) {
        if (g_TOSeqSlots[bank][slot].state == SEQ_SLOT_FREE) {
            if ((g_TOSeqSlots[bank][slot].scene = TkMenuGetSceneHandle(bank, name)) == 0) {
                return 0;
            }
            g_TOSeqSlots[bank][slot].state = SEQ_SLOT_START;
            g_TOSeqSlots[bank][slot].keep = 1;
            strcpy(g_TOSeqSlots[bank][slot].name, name);
            break;
        }
    }
    return slot != SEQ_SLOT_COUNT;
}

/* The same for a scene that is drawn until it is stopped. */
int TOSeqStartSceneDrawContinue(int bank, const char *name)
{
    int slot;

    for (slot = 0; slot < SEQ_SLOT_COUNT; slot++) {
        if (strcmp(name, g_TOSeqSlots[bank][slot].name) == 0) {
            return 0;
        }
    }
    for (slot = 0; slot < SEQ_SLOT_COUNT; slot++) {
        if (g_TOSeqSlots[bank][slot].state == SEQ_SLOT_FREE) {
            if ((g_TOSeqSlots[bank][slot].scene = TkMenuGetSceneHandle(bank, name)) == 0) {
                return 0;
            }
            g_TOSeqSlots[bank][slot].state = SEQ_SLOT_START;
            g_TOSeqSlots[bank][slot].loop = 1;
            strcpy(g_TOSeqSlots[bank][slot].name, name);
            break;
        }
    }
    return slot != SEQ_SLOT_COUNT;
}

int TOSeqStopScene(int bank, const char *name)
{
    int slot;

    for (slot = 0; slot < SEQ_SLOT_COUNT; slot++) {
        if ((g_TOSeqSlots[bank][slot].state >= SEQ_SLOT_START && g_TOSeqSlots[bank][slot].state < SEQ_SLOT_STOP) && strcmp(name, g_TOSeqSlots[bank][slot].name) == 0) {
            g_TOSeqSlots[bank][slot].state = SEQ_SLOT_STOP;
            g_TOSeqSlots[bank][slot].name[0] = 0;
            break;
        }
    }
    return slot != SEQ_SLOT_COUNT;
}

/* Stops the running scenes, except those started with NoErase. */
void TOSeqStopExecScene(int bank)
{
    TOSeqSlot *entry = g_TOSeqSlots[bank];
    int slot;

    for (slot = 0; slot < SEQ_SLOT_COUNT; slot++) {
        if (entry->keep != 1 && (entry->state >= SEQ_SLOT_RUN && entry->state < SEQ_SLOT_STOP)) {
            entry->state = SEQ_SLOT_STOP;
            entry->name[0] = 0;
        }
        entry++;
    }
}

/* The same, with the scenes that have not begun yet. */
void TOSeqInitScene(int bank)
{
    TOSeqSlot *entry = g_TOSeqSlots[bank];
    int slot;

    for (slot = 0; slot < SEQ_SLOT_COUNT; slot++) {
        if (entry->keep != 1 && (entry->state >= SEQ_SLOT_START && entry->state < SEQ_SLOT_STOP)) {
            entry->state = SEQ_SLOT_STOP;
            entry->name[0] = 0;
        }
        entry++;
    }
}

void TOSeqInitAllScene(int bank)
{
    TOSeqSlot *entry = g_TOSeqSlots[bank];
    int slot;

    for (slot = 0; slot < SEQ_SLOT_COUNT; slot++) {
        if (entry->state >= SEQ_SLOT_START && entry->state < SEQ_SLOT_STOP) {
            entry->state = SEQ_SLOT_STOP;
            entry->name[0] = 0;
        }
        entry++;
    }
}

int TOSeqHasScene(int bank, const char *name)
{
    int slot;

    for (slot = 0; slot < SEQ_SLOT_COUNT; slot++) {
        if (strcmp(name, g_TOSeqSlots[bank][slot].name) == 0) {
            return 1;
        }
    }
    return 0;
}

void TOSeqClearSlots(void)
{
    TOSeqSlot *entry;
    int bank;
    int slot;

    for (bank = 0; bank < SEQ_BANK_COUNT; bank++) {
        entry = g_TOSeqSlots[bank];
        for (slot = SEQ_SLOT_COUNT - 1; slot >= 0; slot--) {
            entry->state = SEQ_SLOT_FREE;
            entry->name[0] = 0;
            entry++;
        }
    }
}

/* Frees the slots without stopping their scenes. */
void TOSeqBuffFlashScene(int bank)
{
    TOSeqSlot *entry = g_TOSeqSlots[bank];
    int slot;

    for (slot = SEQ_SLOT_COUNT - 1; slot >= 0; slot--) {
        entry->state = SEQ_SLOT_FREE;
        entry->name[0] = 0;
        entry++;
    }
}

int TOSeqGetSceneStatus(int bank, const char *name)
{
    int slot;

    for (slot = 0; slot < SEQ_SLOT_COUNT; slot++) {
        if (strcmp(name, g_TOSeqSlots[bank][slot].name) == 0) {
            return g_TOSeqSlots[bank][slot].state;
        }
    }
    return 0;
}

int TOSeqCheckTermScene(int bank, const char *name)
{
    int ended;
    int slot;

    for (slot = 0, ended = 1; slot < SEQ_SLOT_COUNT; slot++) {
        if (strcmp(name, g_TOSeqSlots[bank][slot].name) == 0) {
            if (TkMenuIsTermScene(bank, g_TOSeqSlots[bank][slot].scene) == 0) {
                ended = 0;
            }
            return ended;
        }
    }
    return 0;
}

void TOSeqSetScenePosByName(int bank, const char *name, int x, int y)
{
    int slot;

    for (slot = 0; slot < SEQ_SLOT_COUNT; slot++) {
        if (strcmp(name, g_TOSeqSlots[bank][slot].name) == 0) {
            TkMenuSetSceneOffset(bank, g_TOSeqSlots[bank][slot].scene, x, y);
        }
    }
}
