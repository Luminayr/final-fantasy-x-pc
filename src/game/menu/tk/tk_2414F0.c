/* tu_267 0x2414f0-0x2416c0: low; ~Tk (config/tu_map.tsv) */
/* Dummy controller of the menu: buttons and analog sticks that event scripts set in place of the real pad, used by
 * the menu tutorials. New values wait in a second slot and become current when TOMenuGetPadStatus (to_21FDD8.c) reads
 * the pad for the frame. */
#include "common.h"
#include "ffx/menu_tk_ui_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/menu_tk_ext.h"
#include "ffx/particle_tables.h"
#include "ffx/tk_sprite.h"
#include "ffx/op_pad.h"

/* Index of g_TkMenuDummyControler, and of the two arrays of a stick */
enum { DUMMY_PAD = 0, DUMMY_PAD_NEXT = 1 };
enum { DUMMY_X = 0, DUMMY_X_NEXT = 1, DUMMY_Y = 2, DUMMY_Y_NEXT = 3 };

enum { DUMMY_STICK_CENTER = 0x80 };

void TkMenuSetDummyControlerFlag(int flag) {
    g_TkMenuDummyControlerFlag = flag;
}

int TkMenuGetDummyControlerFlag(void) {
    return g_TkMenuDummyControlerFlag;
}

int TkMenuGetDummyControler(void) {
    return g_TkMenuDummyControler[DUMMY_PAD];
}

int TkMenuGetDummyControlerR(void) {
    return g_TkMenuDummyControler[DUMMY_PAD];
}

int TkMenuGetDummyControlerT(void) {
    return g_TkMenuDummyControler[DUMMY_PAD];
}

int TOMenuGetDummyAnalogControler(int axis) {
    switch (axis) {
    case PAD_AXIS_LEFT_X:
        return g_TkMenuDummyAnalogLeft[DUMMY_X];
    case PAD_AXIS_LEFT_Y:
        return g_TkMenuDummyAnalogLeft[DUMMY_Y];
    case PAD_AXIS_RIGHT_X:
        return g_TkMenuDummyAnalogRight[DUMMY_X];
    case PAD_AXIS_RIGHT_Y:
        return g_TkMenuDummyAnalogRight[DUMMY_Y];
    }
    return DUMMY_STICK_CENTER;
}

void TkMenuSetDummyControlerPending(int pad) {
    g_TkMenuDummyControlerPending = pad;
}

void TOMenuSetDummyAnalogControler(int axis, u8 value) {
    switch (axis) {
    case PAD_AXIS_LEFT_X:
        g_TkMenuDummyAnalogLeft[DUMMY_X_NEXT] = value;
        break;
    case PAD_AXIS_LEFT_Y:
        g_TkMenuDummyAnalogLeft[DUMMY_Y_NEXT] = value;
        break;
    case PAD_AXIS_RIGHT_X:
        g_TkMenuDummyAnalogRight[DUMMY_X_NEXT] = value;
        break;
    case PAD_AXIS_RIGHT_Y:
        g_TkMenuDummyAnalogRight[DUMMY_Y_NEXT] = value;
        break;
    }
}

void TkMenuSndUpdate(void) { TkSndUpdate(); }

void TkMenuFlushDummyControler(void) {
    g_TkMenuDummyControler[DUMMY_PAD] = g_TkMenuDummyControler[DUMMY_PAD_NEXT];
    g_TkMenuDummyControler[DUMMY_PAD_NEXT] = 0;
    g_TkMenuDummyAnalogLeft[DUMMY_X] = g_TkMenuDummyAnalogLeft[DUMMY_X_NEXT];
    g_TkMenuDummyAnalogLeft[DUMMY_X_NEXT] = DUMMY_STICK_CENTER;
    g_TkMenuDummyAnalogLeft[DUMMY_Y] = g_TkMenuDummyAnalogLeft[DUMMY_Y_NEXT];
    g_TkMenuDummyAnalogLeft[DUMMY_Y_NEXT] = DUMMY_STICK_CENTER;
    g_TkMenuDummyAnalogRight[DUMMY_X] = g_TkMenuDummyAnalogRight[DUMMY_X_NEXT];
    g_TkMenuDummyAnalogRight[DUMMY_X_NEXT] = DUMMY_STICK_CENTER;
    g_TkMenuDummyAnalogRight[DUMMY_Y] = g_TkMenuDummyAnalogRight[DUMMY_Y_NEXT];
    g_TkMenuDummyAnalogRight[DUMMY_Y_NEXT] = DUMMY_STICK_CENTER;
}

void TkMenuDraw(void) {
}

void TkMenuInitDummyControler(void) {
    g_TkMenuDummyControler[DUMMY_PAD] = 0;
    g_TkMenuDummyControler[DUMMY_PAD_NEXT] = 0;
    g_TkMenuDummyControlerFlag = 0;
}
