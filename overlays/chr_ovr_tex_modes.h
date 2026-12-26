#ifndef FFX_OVERLAY_CHR_OVR_TEX_MODES_H
#define FFX_OVERLAY_CHR_OVR_TEX_MODES_H

/* EgoChrOvr_set_tex_mode: with or without the texture of the character, with or without a TEX0 of the caller. */
enum ChrOvrTexModes {
    CHR_OVR_TEX_CHARACTER = 0,
    CHR_OVR_TEX_GIVEN = 1,
    CHR_OVR_TEX_BOTH = 2
};

#endif
