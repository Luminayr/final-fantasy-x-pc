#ifndef FFX_SOUND_H
#define FFX_SOUND_H

/* Sound systems, see docs/SOUND.md. iop: the game's own driver, with an emulated sound chip. null: silence. */
int ffxSoundSelect(const char *name);      /* 0 on success */
void ffxSoundReport(void);                 /* when the program stops; ends the wave file */

#endif
