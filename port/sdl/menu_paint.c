/* The Escape menu in the style of the game's Config screen: brush strokes, black fields, an orange stroke under what is chosen.
 * Everything is drawn here; nothing comes from the disc. The picture is opaque. Measures are those of a screen of 1280 x 960. */
#include "menu.h"
#include <SDL3/SDL.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#endif
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "../third_party/stb_truetype.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "../third_party/ibm_plex_sans.ttf.inc"

enum { WIDTH = 1280, HEIGHT = 960, ROW_TOP = 200, ROW_STEP = 70, ROW_HEIGHT = 56, LABEL_END = 410, VALUE_LEFT = 462, VALUE_RIGHT = 1170,
       VALUE_MIDDLE = 780, VALUE_ONE = 640, VALUE_TWO = 920, TAB_TOP = 94, TAB_HEIGHT = 56, TAB_LEFT = 136, TAB_GAP = 26,
       BUTTON_TOP = 834, BUTTON_WIDTH = 340, BUTTON_STEP = 380, BUTTON_HEIGHT = 52, TEXT = 30 };

typedef struct Color {
    float r, g, b;
} Color;

static const Color s_White = { .96f, .96f, .96f }, s_Grey = { .82f, .82f, .84f }, s_Black = { .06f, .06f, .07f },
                   s_Navy = { .16f, .16f, .36f }, s_Gold = { .98f, .76f, .15f };

/* A picture with its scale: x, y of the 1280 x 960 area in it */
typedef struct Painter {
    MenuImage *image;
    float unit, left, top;
} Painter;

static Painter painter(MenuImage *image)
{
    Painter p = { image, 0, 0, 0 };
    float across = (float)image->width / WIDTH, down = (float)image->height / HEIGHT;

    p.unit = across < down ? across : down;
    p.left = floorf((image->width - WIDTH * p.unit) / 2);
    p.top = floorf((image->height - HEIGHT * p.unit) / 2);
    return p;
}

int menuImageSize(MenuImage *image, int width, int height)
{
    uint32_t *pixels;

    if (image->pixels && image->width == width && image->height == height) {
        return 0;
    }
    pixels = realloc(image->pixels, (size_t)width * height * 4);
    if (!pixels) {
        return -1;
    }
    image->pixels = pixels;
    image->width = width;
    image->height = height;
    return 0;
}

/* ---- pixels ---- */

static float clamp(float v)
{
    return v < 0 ? 0 : v > 1 ? 1 : v;
}

static uint32_t pack(Color c)
{
    return 0xFF000000u | (uint32_t)(clamp(c.b) * 255 + .5f) << 16 | (uint32_t)(clamp(c.g) * 255 + .5f) << 8 | (uint32_t)(clamp(c.r) * 255 + .5f);
}

static Color mix(Color a, Color b, float t)
{
    return (Color){ a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t };
}

static void blend(MenuImage *image, int x, int y, uint32_t color, float cover)
{
    uint32_t *p, a, i, out = 0xFF000000u;

    if (x < 0 || y < 0 || x >= image->width || y >= image->height || cover <= 0) {
        return;
    }
    p = &image->pixels[(size_t)y * image->width + x];
    a = (uint32_t)(clamp(cover) * 256);
    for (i = 0; i < 24; i += 8) {
        out |= ((*p >> i & 255) * (256 - a) + (color >> i & 255) * a) >> 8 << i;
    }
    *p = out;
}

static float noise(int n)      /* -1 to 1 */
{
    unsigned u = (unsigned)n;

    u = u << 13 ^ u;
    return 1 - (float)((u * (u * u * 15731u + 789221u) + 1376312589u) & 0x7FFFFFFF) / 1073741824.0f;
}

static float rag(float y, int seed)
{
    int i = (int)floorf(y);
    float f = y - (float)i;

    return noise(i + seed * 977) * (1 - f) + noise(i + 1 + seed * 977) * f;
}

/* ---- strokes, in units ---- */

/* A band from x to x + w whose colour runs from a to b. tornLeft and tornRight say how far its ends are frayed; both lie around the
 * band's end. The fringe depends on the place in the picture only, so it does not move when the menu is painted again. */
static void stroke(const Painter *p, float x, float y, float w, float h, Color a, Color b, float tornLeft, float tornRight, int seed)
{
    MenuImage *image = p->image;
    int x0 = (int)(p->left + (x - tornLeft) * p->unit), x1 = (int)(p->left + (x + w + tornRight) * p->unit);
    int y0 = (int)(p->top + y * p->unit + .5f), y1 = (int)(p->top + (y + h) * p->unit + .5f);
    int i, j;

    if (x <= 0 && tornLeft == 0) {
        x0 = 0;                          /* bands that begin at the edge do so in a wide window too */
    }
    if (x + w >= WIDTH && tornRight == 0) {
        x1 = image->width;
    }
    x0 = x0 < 0 ? 0 : x0;
    x1 = x1 > image->width ? image->width : x1;
    for (j = y0 < 0 ? 0 : y0; j < y1 && j < image->height; j++) {
        float line = (float)(j - y0) / p->unit;
        float ragged = .65f * rag(line / 3, seed) + .35f * rag(line / 7, seed + 5);
        float right = w - tornRight * .6f + ragged * tornRight * .8f, left = tornLeft * .2f + ragged * tornLeft * .6f;
        int dryRight = rag(line / 1.6f, seed + 9) > .15f, dryLeft = rag(line / 1.6f, seed + 19) > .2f;

        for (i = x0; i < x1; i++) {
            float at = ((float)i + .5f - p->left) / p->unit - x, cover = 1;
            uint32_t color = pack(mix(a, b, clamp(at / w)));

            if (tornRight > 0 && at > right) {
                cover = dryRight && at < right + tornRight * .7f ? .75f : 1 - (at - right) / (tornRight * .1f);
            } else if (tornLeft > 0 && at < left) {
                cover = dryLeft && at > left - tornLeft * .7f ? .75f : 1 - (left - at) / (tornLeft * .1f);
            }
            if (cover >= 1) {
                image->pixels[(size_t)j * image->width + i] = color;
            } else {
                blend(image, i, j, color, cover);
            }
        }
    }
}

static void fill(const Painter *p, float x, float y, float w, float h, Color c)
{
    stroke(p, x, y, w, h, c, c, 0, 0, 0);
}

/* A triangle with its base at x and its point to the right (1) or left (-1). `shade` darkens it downwards. */
static void triangle(const Painter *p, float x, float y, float size, int direction, Color c, float shade)
{
    float u = p->unit, half = size * u, length = size * 1.75f * u, cx = p->left + x * u, cy = p->top + y * u;
    int i, j;

    for (j = (int)floorf(-half); j <= (int)half; j++) {
        Color line = mix(c, (Color){ 0, 0, 0 }, shade * ((float)j / half + 1) / 2);

        for (i = 0; i < (int)length; i++) {
            float reach = half * (1 - (float)i / length);

            blend(p->image, (int)(cx + (float)(direction * i)), (int)(cy + (float)j), pack(line), reach - fabsf((float)j) + .5f);
        }
    }
}

/* The game's cursor: a silver arrow in a golden ring */
static void cursor(const Painter *p, float x, float y)
{
    float u = p->unit, cx = p->left + x * u, cy = p->top + y * u;
    int reach = (int)(26 * u), i, j;

    for (j = -reach; j <= reach; j++) {
        for (i = -reach; i <= reach; i++) {
            float at = sqrtf((float)(i * i + j * j)) / u, grain = noise((int)((float)i / u) * 31 + (int)((float)j / u) * 57);

            blend(p->image, (int)cx + i, (int)cy + j, pack((Color){ .98f, .76f + .1f * grain, .12f }), (1 - fabsf(at - 17) / 7) * 1.6f);
        }
    }
    triangle(p, x - 13, y, 17, 1, (Color){ .08f, .07f, .1f }, 0);
    triangle(p, x - 10, y, 12.5f, 1, (Color){ .97f, .97f, .98f }, .55f);
}

/* ---- text ---- */

typedef enum Align { LEFT, CENTRE, RIGHT } Align;

static stbtt_fontinfo *font(void)
{
    static stbtt_fontinfo info;
    static int ready;

    if (!ready) {
        ready = stbtt_InitFont(&info, ibm_plex_sans_ttf, 0) ? 1 : -1;
    }
    return ready > 0 ? &info : 0;
}

static float textWidth(const char *text, float size)
{
    int advance, bearing, sum = 0;
    Uint32 c;

    if (!font()) {
        return 0;
    }
    while ((c = SDL_StepUTF8(&text, 0)) != 0) {
        stbtt_GetCodepointHMetrics(font(), (int)c, &advance, &bearing);
        sum += advance;
    }
    return (float)sum * stbtt_ScaleForMappingEmToPixels(font(), size);
}

/* Slightly bold with a hard shadow, as the game writes. y is the base line. A text wider than `most` is cut short. */
static void text(const Painter *p, float x, float y, float size, const char *string, Color c, Align align, float most)
{
    static const float copies[4][2] = { { .09f, .09f }, { .05f, .05f }, { 0, 0 }, { .03f, 0 } };
    float em = size * p->unit, scale, px, py;
    char cut[256];
    int copy, advance, bearing;
    size_t n;

    if (!font()) {
        return;
    }
    SDL_strlcpy(cut, string, sizeof(cut));
    for (n = strlen(cut); n && most > 0 && textWidth(cut, size) > most;) {
        for (n--; n && ((unsigned char)string[n] & 0xC0) == 0x80; n--) {
        }
        SDL_strlcpy(cut + n, "...", sizeof(cut) - n);
    }
    scale = stbtt_ScaleForMappingEmToPixels(font(), em);
    px = p->left + x * p->unit - (align == LEFT ? 0 : align == CENTRE ? textWidth(cut, em) / 2 : textWidth(cut, em));
    py = p->top + y * p->unit;
    for (copy = 0; copy < 4; copy++) {
        uint32_t color = copy < 2 ? 0xFF000000u : pack(c);
        const char *at = cut;
        float pen = px + copies[copy][0] * em;
        Uint32 code;

        while ((code = SDL_StepUTF8(&at, 0)) != 0) {
            int w, h, ox, oy, i, j;
            unsigned char *glyph = stbtt_GetCodepointBitmap(font(), scale, scale, (int)code, &w, &h, &ox, &oy);

            for (j = 0; glyph && j < h; j++) {
                for (i = 0; i < w; i++) {
                    blend(p->image, (int)(pen + .5f) + ox + i, (int)(py + copies[copy][1] * em + .5f) + oy + j, color,
                          (float)glyph[j * w + i] / 255 * (copy < 2 ? .85f : 1));
                }
            }
            stbtt_FreeBitmap(glyph, 0);
            stbtt_GetCodepointHMetrics(font(), (int)code, &advance, &bearing);
            pen += (float)advance * scale;
        }
    }
}

/* ---- the menu ---- */

static void underline(const Painter *p, float x, float y, float w, int seed)
{
    stroke(p, x, y, w, 14, (Color){ .80f, .38f, .05f }, (Color){ .72f, .33f, .04f }, 6, 14, seed);
}

static void background(const Painter *p)
{
    MenuImage *image = p->image;
    int i;

    for (i = 0; i < image->width; i++) {
        image->pixels[i] = pack(mix((Color){ .41f, .65f, .78f }, (Color){ .72f, .74f, .55f }, (float)i / (float)image->width));
    }
    for (i = 1; i < image->height; i++) {
        memcpy(image->pixels + (size_t)i * image->width, image->pixels, (size_t)image->width * 4);
    }
}

static void row(const Painter *p, const Menu *m, int index, float y)
{
    MenuRow r;
    int selected = index == m->row;
    float base = y + 38, most = 340;

    menuRow(m, index, &r);
    stroke(p, 0, y + ROW_HEIGHT - 1, 400, 5, (Color){ .18f, .28f, .33f }, (Color){ .22f, .30f, .33f }, 0, 40, 40 + index);
    stroke(p, 0, y, LABEL_END, ROW_HEIGHT, (Color){ .44f, .42f, .66f }, (Color){ .30f, .20f, .38f }, 0, 60, 20 + index);
    stroke(p, VALUE_LEFT, y + 3, VALUE_RIGHT - VALUE_LEFT, ROW_HEIGHT - 4, s_Black, s_Black, 18, 0, 60 + index);
    text(p, 100, base, TEXT, r.label, s_White, LEFT, 290);
    if (r.kind == MENU_ROW_SWITCH) {
        float x = r.chosen ? VALUE_TWO : VALUE_ONE, w = textWidth(r.choices[r.chosen], TEXT);

        underline(p, x - w / 2, y + 40, w, 80 + index);
        text(p, VALUE_ONE, base - 1, TEXT, r.choices[0], s_White, CENTRE, 0);
        text(p, VALUE_TWO, base - 1, TEXT, r.choices[1], s_White, CENTRE, 0);
    } else {
        if (r.kind == MENU_ROW_STEP) {
            Color arrow = selected ? s_Gold : (Color){ .6f, .6f, .62f };

            triangle(p, VALUE_MIDDLE - 190, y + 29, 9, -1, arrow, 0);
            triangle(p, VALUE_MIDDLE + 190, y + 29, 9, 1, arrow, 0);
        } else {
            most = 600;
        }
        text(p, VALUE_MIDDLE + (r.kind == MENU_ROW_STEP ? 0 : 36), base - 1, TEXT, r.value,
             m->capturing && selected ? s_Gold : s_White, CENTRE, most);
    }
    if (selected) {
        cursor(p, 58, y + ROW_HEIGHT / 2);
    }
}

void menuPaint(MenuImage *image, const Menu *m)
{
    Painter p = painter(image);
    int rows = menuRows(m->page), i;
    float x = TAB_LEFT;

    background(&p);
    fill(&p, 0, 0, WIDTH, 26, (Color){ .97f, .75f, .28f });
    stroke(&p, 0, 17, WIDTH - 110, 62, s_Black, s_Black, 0, 110, 4);
    text(&p, 34, 16, 20, "HELP", (Color){ .35f, .85f, .72f }, LEFT, 0);
    text(&p, 80, 60, 29, menuHelp(m), s_White, LEFT, WIDTH - 230);

    stroke(&p, 130, TAB_TOP, WIDTH - 190, TAB_HEIGHT, (Color){ .12f, .12f, .13f }, (Color){ .12f, .12f, .13f }, 26, 0, 6);
    for (i = 0; i < MENU_PAGES; i++) {
        float w = textWidth(menuPageName(i), 27);

        if (i == m->page) {
            underline(&p, x + 2, 133, w * .9f, 8 + i);
        }
        text(&p, x, 131, 27, menuPageName(i), i == m->page ? s_White : s_Grey, LEFT, 0);
        x += w + TAB_GAP;
    }
    fill(&p, 0, 162, WIDTH, 22, s_Navy);
    stroke(&p, 1192, 162, 34, HEIGHT - 162, s_Navy, s_Navy, 0, 0, 0);
    if (rows > MENU_VISIBLE) {
        float height = MENU_VISIBLE * ROW_STEP - 14, part = height / (float)rows;

        fill(&p, 1200, ROW_TOP, 18, height, (Color){ .05f, .05f, .10f });
        fill(&p, 1200, ROW_TOP + part * (float)m->scroll, 18, part * MENU_VISIBLE, (Color){ .85f, .87f, .92f });
    }
    for (i = 0; i < MENU_VISIBLE && m->scroll + i < rows; i++) {
        row(&p, m, m->scroll + i, (float)(ROW_TOP + i * ROW_STEP));
    }
    for (i = 0; i < MENU_ACTIONS; i++) {
        int selected = m->row >= rows && m->action == i;
        float left = 60 + (float)(i * BUTTON_STEP);

        stroke(&p, left, BUTTON_TOP, BUTTON_WIDTH, BUTTON_HEIGHT, (Color){ .31f, .22f, .52f }, (Color){ .40f, .29f, .55f }, 14, 0, 95 + i);
        text(&p, left + 48, BUTTON_TOP + 36, 28, menuActionName(i), i == MENU_QUIT ? (Color){ 1, .66f, .58f } : s_White, LEFT, 0);
        if (selected) {
            cursor(&p, left + 14, BUTTON_TOP + BUTTON_HEIGHT / 2);
        }
    }
    fill(&p, 0, HEIGHT - 54, WIDTH, 54, s_Black);
    text(&p, 34, HEIGHT - 19, 23, "Arrows select and change     Tab / L1 R1 page     Enter / Cross confirm     Esc / Circle resume",
         (Color){ .80f, .82f, .86f }, LEFT, WIDTH - 60);
}

void menuPaintLabel(MenuImage *image, const char *string)
{
    Painter p = { image, (float)image->height / 40, 0, 0 };

    fill(&p, 0, 0, WIDTH, 40, s_Black);
    text(&p, (float)image->width / p.unit / 2, 28, 24, string, s_White, CENTRE, 0);
}

MenuPlace menuAt(const MenuImage *image, const Menu *m, float px, float py)
{
    Painter p = painter((MenuImage *)image);
    MenuPlace place = { MENU_AT_NOTHING, 0, 0 };
    float x = (px - p.left) / p.unit, y = (py - p.top) / p.unit, at = TAB_LEFT;
    int i;

    if (y >= TAB_TOP && y < TAB_TOP + TAB_HEIGHT) {
        for (i = 0; i < MENU_PAGES; i++) {
            float w = textWidth(menuPageName(i), 27);

            if (x >= at - TAB_GAP / 2 && x < at + w + TAB_GAP / 2) {
                place.what = MENU_AT_PAGE;
                place.index = i;
            }
            at += w + TAB_GAP;
        }
    } else if (y >= ROW_TOP && y < ROW_TOP + MENU_VISIBLE * ROW_STEP && x < VALUE_RIGHT) {
        i = m->scroll + (int)(y - ROW_TOP) / ROW_STEP;
        if (i < menuRows(m->page)) {
            place.what = MENU_AT_ROW;
            place.index = i;
            place.side = x < VALUE_LEFT ? 0 : x < VALUE_MIDDLE ? -1 : 1;
        }
    } else if (y >= BUTTON_TOP && y < BUTTON_TOP + BUTTON_HEIGHT && x >= 46) {
        i = (int)(x - 46) / BUTTON_STEP;
        if (i < MENU_ACTIONS && x - 46 - (float)(i * BUTTON_STEP) < BUTTON_WIDTH + 14) {
            place.what = MENU_AT_ACTION;
            place.index = i;
        }
    }
    return place;
}
