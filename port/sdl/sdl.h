#ifndef FFX_SDL_H
#define FFX_SDL_H

/* Internal interface of port/sdl. Everything here runs on main()'s stack (sdlCall). */
#include "sdl_host.h"
#include "../platform/platform.h"
#include "../platform/host.h"
#include "renderer.h"
#include <SDL3/SDL.h>

int sdlFastForward(void);
void sdlRestartClock(void);    /* after opening or refilling the audio device */
int sdlSoundAdjust(void);      /* nanoseconds to add to the next field */

/* gpu.c: one device for the renderer and the window. NULL if there is none; sdlDeviceError says why. */
SDL_GPUDevice *sdlDevice(void);
const char *sdlDeviceError(void);
/* If the GPU renderer is on: puts the picture of the display controller into a texture, without a detour through main memory.
 * Returns the texture and its size, or 0. Work that waits is recorded into the command buffer first. */
SDL_GPUTexture *gpuDisplay(SDL_GPUCommandBuffer *commands, const FfxDisplayState *display, int *width, int *height);
void gpuSubmitted(void);      /* the command buffer of gpuDisplay was submitted */

#endif
