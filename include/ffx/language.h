#ifndef FFX_LANGUAGE_H
#define FFX_LANGUAGE_H

/* FFXGetLang: the language of the disc. The names follow the strings of MsSetCountryName; GetSaveProductCode agrees. */
enum {
    FFX_LANG_JP = 0, FFX_LANG_US = 1, FFX_LANG_DE = 2, FFX_LANG_FR = 3, FFX_LANG_IT = 4, FFX_LANG_ES = 5, FFX_LANG_UK = 6
};

/* TOGetFFXLang: the same with another order, and FFX_LANG_JP divided by FFXGetAsiaMode (1 or 2; which release has
 * which is not known). Only the Japanese and the Asian discs can switch between Japanese and English texts. */
enum {
    TO_LANG_JP = 0, TO_LANG_US = 1, TO_LANG_UK = 2, TO_LANG_DE = 3, TO_LANG_FR = 4, TO_LANG_IT = 5, TO_LANG_ES = 6,
    TO_LANG_ASIA_1 = 0x11, TO_LANG_ASIA_2 = 0x12
};

/* TOGetFFXVideoMode: the limit timer counts 30 frames a second in the first, 25 in the second */
enum { TO_VIDEO_30_FPS = 0, TO_VIDEO_25_FPS = 1 };

#endif /* FFX_LANGUAGE_H */
