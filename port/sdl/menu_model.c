/* What the Escape menu holds and how it reacts. */
#include "menu.h"
#include <SDL3/SDL.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

typedef struct Choice {
    const char *label, *help;
    size_t offset;
    int count;
    const char *const *names;   /* two: both are shown side by side */
    int clamp;                  /* stops at the ends */
} Choice;

static const char *const s_OffOn[] = { "OFF", "ON" };
static const char *const s_OnOff[] = { "ON", "OFF" };
static const char *const s_Aspect[] = { "4:3", "16:10", "16:9", "21:9" };
static const char *const s_Resolution[] = { "1x", "2x", "3x", "4x", "5x" };
static const char *const s_Vsync[] = { "Auto", "On", "Off" };
static const char *const s_Scaling[] = { "Smooth", "Sharp", "Pixels" };
static const char *const s_Sharpen[] = { "Off", "Subtle", "Medium", "Strong" };
static const char *const s_Bloom[] = { "Off", "Subtle", "Medium", "Strong" };
static const char *const s_ColorGrade[] = { "PS2 Authentic", "De-band", "Subtle", "Vivid" };
static const char *const s_Crt[] = { "Off", "Scanlines", "Trinitron" };
static const char *const s_Aniso[] = { "Off", "4x", "8x" };
static const char *const s_FpsCap[] = { "Original (50/60 Hz)", "60 FPS", "120 FPS", "144 FPS", "Monitor Refresh" };
static const char *const s_Renderer[] = { "GPU", "Software" };
static const char *const s_Speed[] = { "1x", "1.5x", "2x", "3x", "4x", "8x" };
static const char *const s_Encounters[] = { "Normal", "None", "More (3x)" };
static const char *const s_BugfixPreset[] = { "Vanilla", "Recommended" };
static const char *const s_ButtonPrompts[] = { "Auto", "PlayStation", "Xbox", "Nintendo", "Keyboard" };
static const char *const s_Vibration[] = { "Off", "25%", "50%", "75%", "100%" };
static const char *const s_Volume[] = { "0%", "5%", "10%", "15%", "20%", "25%", "30%", "35%", "40%", "45%", "50%",
                                        "55%", "60%", "65%", "70%", "75%", "80%", "85%", "90%", "95%", "100%" };

#define CHOICE(label, member, names, clamp, help) { label, help, offsetof(Settings, member), sizeof(names) / sizeof(*names), names, clamp }
static const Choice s_Graphics[] = {
    CHOICE("Fullscreen", fullscreen, s_OffOn, 0, "Use the whole screen. F11 does the same."),
    CHOICE("Aspect ratio", aspect, s_Aspect, 1, "Wide scenes show more at the sides. Movies and menus stay 4:3."),
    CHOICE("Resolution", resolution, s_Resolution, 1, "How finely the GPU draws. 1x is the original, 512 by 416."),
    CHOICE("Picture scaling", scaling, s_Scaling, 0, "How the game's picture is enlarged to the window."),
    CHOICE("Sharpening (CAS)", sharpen, s_Sharpen, 1, "AMD FidelityFX Contrast Adaptive Sharpening without ringing."),
    CHOICE("Bloom glow", bloom, s_Bloom, 1, "Soft glow for pyreflies, magic, water and Zanarkand lights."),
    CHOICE("Color polish", colorGrade, s_ColorGrade, 0, "32-bit de-banding and optional vibrance. Authentic keeps PS2 output."),
    CHOICE("CRT filter", crt, s_Crt, 0, "Optional CRT scanlines or Sony Trinitron aperture grille."),
    CHOICE("Anisotropic filter", aniso, s_Aniso, 1, "Sharper textures on angled floors and roads (GPU renderer)."),
    CHOICE("Smooth pacing", smoothPacing, s_OffOn, 0, "High-precision frame pacing for 60/120Hz displays."),
    CHOICE("Camera smoothing", cameraSmooth, s_OffOn, 0, "Subtle camera matrix smoothing with automatic cut detection."),
    CHOICE("Frame rate", fpsCap, s_FpsCap, 1, "Presentation refresh rate. Game logic stays deterministic at 50/60 Hz."),
    CHOICE("Interpolation", interpolate, s_OffOn, 0, "Interpolate camera and character transforms between logic ticks."),
    CHOICE("VSync", vsync, s_Vsync, 0, "On waits for the screen. Off may tear. The game's speed stays."),
    CHOICE("Renderer", software, s_Renderer, 0, "Software draws the same picture on the processor, more slowly."),
    CHOICE("Frame counter", showFps, s_OffOn, 0, "Show how many pictures the game draws in a second."),
};
static const Choice s_Audio[] = {
    CHOICE("Volume", volume, s_Volume, 1, "Volume of music, voices and effects together."),
    CHOICE("Sound", mute, s_OnOff, 0, "Silence everything without changing the volume."),
    CHOICE("In background", muteInBackground, s_OnOff, 0, "Sound while another window is in front."),
};
static const Choice s_Game[] = {
    CHOICE("Game speed", speed, s_Speed, 1, "F3 cycles speed. Hold Tab: as fast as possible."),
    CHOICE("PAL 60 Hz", pal60, s_OffOn, 0, "Run the PAL disc at full 60 Hz NTSC speed with pitch-correct audio."),
    CHOICE("Background pause", pauseInBackground, s_OffOn, 0, "Stop the game while another window is in front."),
};
static const Choice s_Qol[] = {
    CHOICE("Cutscene skip", cutsceneSkip, s_OffOn, 0, "Press F5 or hold Start+Select to fast-forward cutscenes and dialogue."),
    CHOICE("Random encounters", encounters, s_Encounters, 0, "Normal, disable random encounters, or triple encounter rate (3x)."),
    CHOICE("Shared AP", sharedAp, s_OffOn, 0, "All joined party members earn battle AP without taking a turn."),
    CHOICE("Always Sensor", alwaysSensor, s_OffOn, 0, "Always display enemy HP, MP, and weaknesses in battle."),
    CHOICE("Autosave", autosave, s_OffOn, 0, "Write a backup save (autosave.bin) on major map and event transitions."),
    CHOICE("Fast Sphere Grid", fastSphereGrid, s_OffOn, 0, "Speed up Sphere Grid cursor and node homing by 3x."),
    CHOICE("Lightning HUD", lightningHud, s_OffOn, 0, "Show the Thunder Plains lightning dodge counter on screen."),
    CHOICE("10x Arena capture", capture10x, s_OffOn, 0, "Capturing 1 fiend counts as 10 for the Monster Arena (max 10)."),
    CHOICE("100% item drops", boostDrops, s_OffOn, 0, "Guarantee post-battle item drops whenever an enemy has a drop item."),
    CHOICE("Lulu Fury fix", luluOverdriveFix, s_OffOn, 0, "Lift Lulu's Fury Overdrive damage penalty and allow Magic Booster."),
    CHOICE("High-poly party", forceHighPoly, s_OffOn, 0, "Use high-poly cutscene models (c101-c108) for party members and Seymour."),
};
static const Choice s_Bugfixes[] = {
    CHOICE("Original bugfixes", bugfixes, s_BugfixPreset, 0, "Master preset: Vanilla PS2 behavior or all recommended bugfixes."),
    CHOICE("Blast Punch hang", fixBlastPunch, s_OffOn, 0, "Overlay 09230: detach particle node before re-init to prevent hang."),
    CHOICE("Delta Attack pointer", fixDeltaAttack, s_OffOn, 0, "Overlays 09559/09655/09711/09712: pass actor instead of Chr pointer."),
    CHOICE("Particle RNG (opu_vran)", fixOpuVran, s_OffOn, 0, "Do not reset VU0 RNG seed back to z after generating w."),
    CHOICE("FMV macroblock pack", fixMoviePack, s_OffOn, 0, "SaMovPackDecodedToU8: pack 12 groups (1 macroblock) instead of 24."),
    CHOICE("Underwater battle SFX", fixUnderwaterSfx, s_OffOn, 0, "Keep se008028.sep in SndSepClearMask during map 32 battle."),
    CHOICE("Misc original bugs", fixMiscBugs, s_OffOn, 0, "TOBtlDrawStatusWin, Sg_EventjumpInit, yiPalette_Update, MsScaleAboutPoint."),
    CHOICE("Widescreen chr clip", fixWidescreenChr, s_OffOn, 0, "Widen character clip frustum and screen bounds in 16:9 / 21:9."),
    CHOICE("EE FPU NaN/Inf guard", fixFpuClamp, s_OffOn, 0, "Prevent IEEE NaN/Inf in cloth physics, polar angles, and geometry."),
};
static const Choice s_Controls[] = {
    CHOICE("Button prompts", buttonPrompts, s_ButtonPrompts, 0, "Controller button names in menus. Auto detects the active gamepad."),
    CHOICE("Vibration strength", vibration, s_Vibration, 1, "The game's own Config must have Vibration on as well."),
};

/* the order of the rows after s_Controls: indices of Settings.keys */
static const unsigned char s_Order[PAD_KEYS] = { 12, 14, 15, 13, 6, 5, 7, 4, 2, 3, 0, 1, 11, 8, 9, 10, 22, 23, 20, 21, 18, 19, 16, 17 };
enum { CONTROLS = sizeof(s_Controls) / sizeof(*s_Controls), DISC_IMAGE = 0, DISC_CARD, DISC_ROWS };

static const Choice *choices(int page, int *count)
{
    switch (page) {
    case MENU_GRAPHICS:
        *count = sizeof(s_Graphics) / sizeof(*s_Graphics);
        return s_Graphics;
    case MENU_CONTROLS:
        *count = CONTROLS;
        return s_Controls;
    case MENU_AUDIO:
        *count = sizeof(s_Audio) / sizeof(*s_Audio);
        return s_Audio;
    case MENU_GAME:
        *count = sizeof(s_Game) / sizeof(*s_Game);
        return s_Game;
    case MENU_QOL:
        *count = sizeof(s_Qol) / sizeof(*s_Qol);
        return s_Qol;
    case MENU_BUGFIXES:
        *count = sizeof(s_Bugfixes) / sizeof(*s_Bugfixes);
        return s_Bugfixes;
    }
    *count = 0;
    return 0;
}

int menuRows(int page)
{
    int count;

    choices(page, &count);
    return page == MENU_CONTROLS ? count + PAD_KEYS : page == MENU_DISC ? DISC_ROWS : count;
}

const char *menuPageName(int page)
{
    static const char *const names[MENU_PAGES] = { "Graphics", "Controls", "Audio", "Game", "QoL", "Bugfixes", "Disc & Saves" };

    return names[page];
}

const char *menuActionName(int action)
{
    static const char *const names[MENU_ACTIONS] = { "Restore defaults", "Resume game", "Quit game" };

    return names[action];
}

static const char *baseName(const char *path)
{
    const char *name = path;

    for (; *path; path++) {
        if ((*path == '/' || *path == '\\') && path[1]) {
            name = path + 1;
        }
    }
    return name;
}

int menuPromptStyle(const Menu *m)
{
    if (m->s.buttonPrompts != PROMPTS_AUTO) {
        return m->s.buttonPrompts;
    }
    return m->detectedPrompts >= PROMPTS_PLAYSTATION && m->detectedPrompts < PROMPTS_COUNT ? m->detectedPrompts : PROMPTS_KEYBOARD;
}

const char *menuFooter(const Menu *m)
{
    switch (menuPromptStyle(m)) {
    case PROMPTS_PLAYSTATION:
        return "D-Pad select and change     L1 / R1 page     Cross confirm     Circle resume";
    case PROMPTS_XBOX:
        return "D-Pad select and change     LB / RB page     A confirm     B resume";
    case PROMPTS_NINTENDO:
        return "D-Pad select and change     L / R page     B confirm     A resume";
    default:
        return "Arrows select and change     Tab page     Enter confirm     Esc resume";
    }
}

static const char *padName(int button, int style)
{
    static const char *const psNames[] = {
        "Cross", "Circle", "Square", "Triangle", "Share", "PS", "Options", "L3", "R3", "L1", "R1",
        "D-pad up", "D-pad down", "D-pad left", "D-pad right",
    };
    static const char *const xboxNames[] = {
        "A", "B", "X", "Y", "View", "Xbox", "Menu", "LS", "RS", "LB", "RB",
        "D-pad up", "D-pad down", "D-pad left", "D-pad right",
    };
    static const char *const nintendoNames[] = {
        "B", "A", "Y", "X", "-", "Home", "+", "LS", "RS", "L", "R",
        "D-pad up", "D-pad down", "D-pad left", "D-pad right",
    };
    static const char *const genericNames[] = {
        "South", "East", "West", "North", "Back", "Guide", "Start", "Left stick", "Right stick", "Left shoulder", "Right shoulder",
        "D-pad up", "D-pad down", "D-pad left", "D-pad right",
    };
    const char *const *names = style == PROMPTS_PLAYSTATION ? psNames :
                               style == PROMPTS_XBOX ? xboxNames :
                               style == PROMPTS_NINTENDO ? nintendoNames : genericNames;
    const char *name;

    if (button == PAD_LEFT_TRIGGER) {
        return style == PROMPTS_PLAYSTATION ? "L2" : style == PROMPTS_XBOX ? "LT" : style == PROMPTS_NINTENDO ? "ZL" : "Left trigger";
    }
    if (button == PAD_RIGHT_TRIGGER) {
        return style == PROMPTS_PLAYSTATION ? "R2" : style == PROMPTS_XBOX ? "RT" : style == PROMPTS_NINTENDO ? "ZR" : "Right trigger";
    }
    if (button >= 0 && button < (int)(sizeof(genericNames) / sizeof(*genericNames))) {
        return names[button];
    }
    name = SDL_GetGamepadStringForButton((SDL_GamepadButton)button);
    return name ? name : "?";
}

static const char *keyName(int scancode)
{
    /* the name in the keyboard's layout, else the American one */
    const char *name = SDL_GetKeyName(SDL_GetKeyFromScancode((SDL_Scancode)scancode, SDL_KMOD_NONE, false));

    if (!name || !*name) {
        name = SDL_GetScancodeName((SDL_Scancode)scancode);
    }
    return name && *name ? name : "?";
}

void menuRow(const Menu *m, int row, MenuRow *r)
{
    static char value[128];
    int count, index;
    const Choice *c = choices(m->page, &count);

    memset(r, 0, sizeof(*r));
    if (row < count) {
        c += row;
        r->label = c->label;
        r->help = c->help;
        r->chosen = *(const int *)((const char *)&m->s + c->offset);
        r->value = c->names[r->chosen];
        r->kind = c->count == 2 ? MENU_ROW_SWITCH : MENU_ROW_STEP;
        if (c->count == 2) {      /* like the game: ON stands on the left */
            int swap = c->names == s_OffOn;

            r->choices[0] = c->names[swap];
            r->choices[1] = c->names[!swap];
            r->chosen ^= swap;
        }
    } else if (m->page == MENU_CONTROLS) {
        index = s_Order[row - count];
        r->label = settingsPadNames[index];
        r->kind = MENU_ROW_BIND;
        r->help = "Press Confirm, then the new key or button. Delete restores the default.";
        if (m->capturing && row == m->row) {
            r->value = index < PAD_BUTTONS ? "Press a key or button..." : "Press a key...";
            r->help = "Escape keeps the old one.";
        } else if (index < PAD_BUTTONS) {
            snprintf(value, sizeof(value), "%s / %s", keyName(m->s.keys[index]), padName(m->s.pads[index], menuPromptStyle(m)));
            r->value = value;
        } else {
            snprintf(value, sizeof(value), "%s", keyName(m->s.keys[index]));
            r->value = value;
        }
    } else if (row == DISC_IMAGE) {
        r->label = "Disc image";
        r->kind = MENU_ROW_OPEN;
        r->value = *m->s.disc ? baseName(m->s.disc) : m->disc ? baseName(m->disc) : "Choose...";
        r->help = "Confirm chooses the image that the game starts with.";
    } else {
        r->label = "Memory card";
        r->kind = MENU_ROW_OPEN;
        r->value = m->card ? "Open folder..." : "None";
        r->help = m->card ? "Your saved games are in this folder." : "This run was started without a card.";
    }
}

const char *menuHelp(const Menu *m)
{
    static const char *const actions[MENU_ACTIONS] = {
        "Restore the settings of this page only.", "Close this menu and go on.", "Progress since the last save is lost.",
    };
    MenuRow r;

    if (*m->status) {
        return m->status;
    }
    if (m->row >= menuRows(m->page)) {
        return actions[m->action];
    }
    menuRow(m, m->row, &r);
    return r.help;
}

void menuStatus(Menu *m, const char *text)
{
    snprintf(m->status, sizeof(m->status), "%s", text);
    m->dirty = 1;
}

void menuOpen(Menu *m)
{
    m->open = m->dirty = 1;
    m->capturing = m->sureToQuit = m->want = 0;
    m->row = m->scroll = 0;
    m->action = MENU_RESUME;
    *m->status = 0;
}

static void changed(Menu *m)
{
    m->changed = m->dirty = 1;
}

void menuScroll(Menu *m, int rows)
{
    int most = menuRows(m->page) - MENU_VISIBLE;
    int scroll = m->scroll + rows;

    scroll = scroll > most ? most : scroll;
    scroll = scroll < 0 ? 0 : scroll;
    m->dirty |= scroll != m->scroll;
    m->scroll = scroll;
}

void menuSelect(Menu *m, int row, int action)
{
    int rows = menuRows(m->page);

    if (m->capturing || (row == m->row && (row < rows || action == m->action))) {
        return;
    }
    m->row = row;
    if (row >= rows) {
        m->action = action;
    } else if (row < m->scroll) {
        menuScroll(m, row - m->scroll);
    } else if (row >= m->scroll + MENU_VISIBLE) {
        menuScroll(m, row - m->scroll - MENU_VISIBLE + 1);
    }
    m->sureToQuit = 0;
    *m->status = 0;
    m->dirty = 1;
}

void menuPage(Menu *m, int page)
{
    m->page = (page + MENU_PAGES) % MENU_PAGES;
    m->row = m->scroll = m->capturing = m->sureToQuit = 0;
    m->action = MENU_RESUME;
    *m->status = 0;
    m->dirty = 1;
}

static void step(Menu *m, int by, int around)
{
    int count, *value, next;
    const Choice *c = choices(m->page, &count);

    if (m->row >= count) {
        return;
    }
    c += m->row;
    value = (int *)((char *)&m->s + c->offset);
    next = *value + by;
    if (c->clamp && !around) {
        next = next < 0 ? 0 : next >= c->count ? c->count - 1 : next;
    }
    next = (next + c->count) % c->count;
    if (next != *value) {
        *value = next;
        if (m->page == MENU_BUGFIXES) {
            if (m->row == 0) {
                m->s.fixBlastPunch = m->s.fixDeltaAttack = m->s.fixOpuVran = m->s.fixMoviePack =
                    m->s.fixUnderwaterSfx = m->s.fixMiscBugs = m->s.fixWidescreenChr = m->s.fixFpuClamp = next;
            } else {
                int all = m->s.fixBlastPunch && m->s.fixDeltaAttack && m->s.fixOpuVran &&
                          m->s.fixMoviePack && m->s.fixUnderwaterSfx && m->s.fixMiscBugs &&
                          m->s.fixWidescreenChr && m->s.fixFpuClamp;
                m->s.bugfixes = all ? 1 : 0;
            }
        }
        *m->status = 0;
        changed(m);
    }
}

static void restore(Menu *m)
{
    int count, i;
    const Choice *c = choices(m->page, &count);

    for (i = 0; i < count; i++) {
        *(int *)((char *)&m->s + c[i].offset) = *(const int *)((const char *)&settingsDefaults + c[i].offset);
    }
    if (m->page == MENU_CONTROLS) {
        memcpy(m->s.keys, settingsDefaults.keys, sizeof(m->s.keys));
        memcpy(m->s.pads, settingsDefaults.pads, sizeof(m->s.pads));
    }
    if (m->page == MENU_DISC) {
        *m->s.disc = 0;
    }
    changed(m);
    menuStatus(m, "The settings of this page are the original ones again.");
}

/* Two buttons never share a key: the one that had it gets the old one. */
static int bind(Menu *m, int *all, int count, int index, int value)
{
    int i;

    *m->status = 0;
    for (i = 0; i < count; i++) {
        if (i != index && all[i] == value) {
            all[i] = all[index];
            snprintf(m->status, sizeof(m->status), "Swapped with %s.", settingsPadNames[i]);
        }
    }
    all[index] = value;
    m->capturing = 0;
    changed(m);
    return 1;
}

static int bindIndex(const Menu *m)
{
    return m->page == MENU_CONTROLS && m->row >= CONTROLS && m->row < CONTROLS + PAD_KEYS ? s_Order[m->row - CONTROLS] : -1;
}

int menuBindKey(Menu *m, int scancode)
{
    /* Escape, the function keys and Tab belong to the program */
    if (!m->capturing || scancode == SDL_SCANCODE_ESCAPE || scancode == SDL_SCANCODE_F2 || scancode == SDL_SCANCODE_F3 ||
        scancode == SDL_SCANCODE_F5 || scancode == SDL_SCANCODE_F6 || scancode == SDL_SCANCODE_F9 ||
        scancode == SDL_SCANCODE_F11 || scancode == SDL_SCANCODE_TAB || scancode <= 0) {
        return 0;
    }
    return bind(m, m->s.keys, PAD_KEYS, bindIndex(m), scancode);
}

int menuBindPad(Menu *m, int button)
{
    if (!m->capturing || bindIndex(m) >= PAD_BUTTONS || button == SDL_GAMEPAD_BUTTON_GUIDE) {
        return 0;
    }
    return bind(m, m->s.pads, PAD_BUTTONS, bindIndex(m), button);
}

static void act(Menu *m)
{
    switch (m->action) {
    case MENU_DEFAULTS:
        restore(m);
        break;
    case MENU_RESUME:
        m->open = 0;
        break;
    case MENU_QUIT:
        if (m->sureToQuit) {
            m->want = MENU_WANT_QUIT;
        } else {
            m->sureToQuit = 1;
            menuStatus(m, "Quit? Progress since the last save is lost. Confirm again to quit.");
        }
        break;
    }
}

static void confirm(Menu *m)
{
    int count;

    choices(m->page, &count);
    if (m->row >= menuRows(m->page)) {
        act(m);
    } else if (m->row < count) {
        step(m, 1, 1);
    } else if (m->page == MENU_CONTROLS) {
        m->capturing = 1;
        *m->status = 0;
    } else if (m->row == DISC_IMAGE) {
        m->want = MENU_WANT_DISC;
    } else if (m->card) {
        m->want = MENU_WANT_CARD;
    }
    m->dirty = 1;
}

void menuInput(Menu *m, MenuInput input)
{
    int rows = menuRows(m->page), index;

    if (m->capturing) {
        if (input == MENU_BACK) {
            m->capturing = 0;
            m->dirty = 1;
        }
        return;
    }
    switch (input) {
    case MENU_UP:
        menuSelect(m, m->row ? m->row - 1 : rows, m->action);
        break;
    case MENU_DOWN:
        menuSelect(m, m->row < rows ? m->row + 1 : 0, m->action);
        break;
    case MENU_LEFT:
    case MENU_RIGHT:
        if (m->row >= rows) {
            menuSelect(m, rows, (m->action + (input == MENU_LEFT ? MENU_ACTIONS - 1 : 1)) % MENU_ACTIONS);
        } else {
            step(m, input == MENU_LEFT ? -1 : 1, 0);
        }
        break;
    case MENU_PREVIOUS:
        menuPage(m, m->page - 1);
        break;
    case MENU_NEXT:
        menuPage(m, m->page + 1);
        break;
    case MENU_CONFIRM:
        confirm(m);
        break;
    case MENU_BACK:
        m->open = 0;
        break;
    case MENU_CLEAR:
        index = bindIndex(m);
        if (index >= 0) {
            bind(m, m->s.keys, PAD_KEYS, index, settingsDefaults.keys[index]);
            if (index < PAD_BUTTONS) {
                bind(m, m->s.pads, PAD_BUTTONS, index, settingsDefaults.pads[index]);
            }
        }
        break;
    }
}
