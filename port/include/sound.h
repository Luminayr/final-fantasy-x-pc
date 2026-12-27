#ifndef FFX_SOUND_H
#define FFX_SOUND_H

/* Sound systems, see docs/SOUND.md. iop: game driver on IOP; native: native C driver; null: silence. */
int ffxSoundSelect(const char *name);      /* 0 on success */
void ffxSoundSetHq(int hq);                /* 1: 32-bit float SPU2 mixing + cubic interpolation */
void ffxSoundReport(void);                 /* when the program stops; ends the wave file */

#endif
