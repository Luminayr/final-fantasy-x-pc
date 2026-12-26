/* The window: presents pictures at the rate of a PAL television, and reads the keyboard and controllers. */
#include "sdl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { FIELD_NS = 20000000, LATE_NS = 200000000 };      /* 50 Hz; so late that it is better to forget it */

static SDL_Window *s_Window;
static SDL_Gamepad *s_Gamepad;
static SDL_GPUTexture *s_Pixels;
static SDL_GPUTransferBuffer *s_Transfer;
static Uint64 s_Next;
static const char *s_Error;

int sdlWindowIsOpen(void)
{
    return s_Window != 0;
}

static void openOnMain(void *arg)
{
    SDL_GPUDevice *device;
    SDL_GPUPresentMode mode = SDL_GPU_PRESENTMODE_VSYNC;

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        s_Error = SDL_GetError();
        return;
    }
    s_Window = SDL_CreateWindow("Final Fantasy X", 1024, 768,
                                SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (*(int *)arg ? SDL_WINDOW_FULLSCREEN : 0));
    if (!s_Window) {
        s_Error = SDL_GetError();
        return;
    }
    device = sdlDevice();
    if (!device) {
        s_Error = sdlDeviceError();
        return;
    }
    if (!SDL_ClaimWindowForGPUDevice(device, s_Window)) {
        s_Error = SDL_GetError();
        return;
    }
    /* the pictures come 50 times a second whatever the screen does: do not wait for it if possible */
    if (SDL_WindowSupportsGPUPresentMode(device, s_Window, SDL_GPU_PRESENTMODE_MAILBOX)) {
        mode = SDL_GPU_PRESENTMODE_MAILBOX;
    }
    SDL_SetGPUSwapchainParameters(device, s_Window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, mode);
    SDL_SetGPUAllowedFramesInFlight(device, 2);
}

const char *sdlWindowOpen(int fullscreen)
{
    s_Error = 0;
    sdlCall(openOnMain, &fullscreen);
    return s_Error;
}

/* ---- pictures ---- */

static SDL_GPUTexture *sendPicture(SDL_GPUCommandBuffer *commands, const FfxPicture *picture)
{
    enum { BYTES = FFX_PICTURE_WIDTH * FFX_PICTURE_HEIGHT * 4 };
    SDL_GPUDevice *device = sdlDevice();
    SDL_GPUTextureTransferInfo from = { .pixels_per_row = (Uint32)picture->width, .rows_per_layer = (Uint32)picture->height };
    SDL_GPUTextureRegion to = { .w = (Uint32)picture->width, .h = (Uint32)picture->height, .d = 1 };
    SDL_GPUCopyPass *pass;
    void *map;

    if (!s_Pixels) {
        SDL_GPUTextureCreateInfo info = {
            .type = SDL_GPU_TEXTURETYPE_2D, .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER,
            .width = FFX_PICTURE_WIDTH, .height = FFX_PICTURE_HEIGHT, .layer_count_or_depth = 1, .num_levels = 1,
        };
        SDL_GPUTransferBufferCreateInfo buffer = { .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, .size = BYTES };

        s_Pixels = SDL_CreateGPUTexture(device, &info);
        s_Transfer = SDL_CreateGPUTransferBuffer(device, &buffer);
    }
    map = SDL_MapGPUTransferBuffer(device, s_Transfer, true);
    if (!map || !s_Pixels) {
        ffxFatal("GPU: %s", SDL_GetError());
    }
    /* Pack the visible rectangle. Some SDL backends treat a partial upload as tightly packed
     * even if pixels_per_row specifies the larger stride of the backing picture. */
    for (int y = 0; y < picture->height; y++) {
        memcpy((u32 *)map + y * picture->width, picture->pixels + y * FFX_PICTURE_WIDTH, picture->width * sizeof(u32));
    }
    SDL_UnmapGPUTransferBuffer(device, s_Transfer);
    from.transfer_buffer = s_Transfer;
    to.texture = s_Pixels;
    pass = SDL_BeginGPUCopyPass(commands);
    SDL_UploadToGPUTexture(pass, &from, &to, true);
    SDL_EndGPUCopyPass(pass);
    return s_Pixels;
}

typedef struct Shown {
    const FfxDisplayState *display;
    SdlPicture picture;
    const char *name;
} Shown;

static void present(const Shown *shown)
{
    SDL_GPUCommandBuffer *commands;
    SDL_GPUTexture *source, *screen = 0;
    const FfxPicture *pixels = 0;
    Uint32 w = 0, h = 0;
    int width = 0, height = 0;

    commands = SDL_AcquireGPUCommandBuffer(sdlDevice());
    if (!commands) {
        ffxFatal("GPU: %s", SDL_GetError());
    }
    source = gpuDisplay(commands, shown->display, &width, &height);
    if (!source) {
        pixels = shown->picture();
        if (pixels && pixels->width && pixels->height) {
            source = sendPicture(commands, pixels);
            width = pixels->width;
            height = pixels->height;
        }
    }
    if (!SDL_WaitAndAcquireGPUSwapchainTexture(commands, s_Window, &screen, &w, &h)) {
        ffxLog("window: %s", SDL_GetError());
    }
    if (screen && source) {
        /* the picture fills a 4:3 screen, whatever its number of pixels */
        SDL_GPUBlitInfo blit = {
            .source = { .texture = source, .w = (Uint32)width, .h = (Uint32)height }, .load_op = SDL_GPU_LOADOP_CLEAR,
            .clear_color = { 0, 0, 0, 1 }, .filter = SDL_GPU_FILTER_LINEAR,
        };

        blit.destination.texture = screen;
        blit.destination.w = w * 3 > h * 4 ? h * 4 / 3 : w;
        blit.destination.h = w * 3 > h * 4 ? h : w * 3 / 4;
        blit.destination.x = (w - blit.destination.w) / 2;
        blit.destination.y = (h - blit.destination.h) / 2;
        SDL_BlitGPUTexture(commands, &blit);
    } else if (screen) {
        SDL_GPUColorTargetInfo target = { .texture = screen, .clear_color = { 0, 0, 0, 1 }, .load_op = SDL_GPU_LOADOP_CLEAR,
                                          .store_op = SDL_GPU_STOREOP_STORE };

        SDL_EndGPURenderPass(SDL_BeginGPURenderPass(commands, &target, 1, 0));
    }
    SDL_SubmitGPUCommandBuffer(commands);
}

static void events(void)
{
    SDL_Event e;

    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_EVENT_QUIT:
            ffxStop("the window was closed");
            break;
        case SDL_EVENT_KEY_DOWN:
            if (e.key.repeat) {
                break;
            }
            if (e.key.scancode == SDL_SCANCODE_F2) {
                ffxRendererNext();
            } else if (e.key.scancode == SDL_SCANCODE_F11) {
                SDL_SetWindowFullscreen(s_Window, !(SDL_GetWindowFlags(s_Window) & SDL_WINDOW_FULLSCREEN));
            }
            break;
        case SDL_EVENT_GAMEPAD_ADDED:
            if (!s_Gamepad) {
                s_Gamepad = SDL_OpenGamepad(e.gdevice.which);
                ffxLog("controller: %s", s_Gamepad ? SDL_GetGamepadName(s_Gamepad) : SDL_GetError());
            }
            break;
        case SDL_EVENT_GAMEPAD_REMOVED:
            if (s_Gamepad && e.gdevice.which == SDL_GetGamepadID(s_Gamepad)) {
                SDL_CloseGamepad(s_Gamepad);
                s_Gamepad = 0;
                ffxLog("the controller is gone");
            }
            break;
        }
    }
}

/* ---- time ---- */

void sdlRestartClock(void)
{
    s_Next = SDL_GetTicksNS();
}

int sdlFastForward(void)
{
    return ffxOptions.fast || SDL_GetKeyboardState(0)[SDL_SCANCODE_TAB];
}

static void pace(void)
{
    Uint64 now = SDL_GetTicksNS();

    if (sdlFastForward()) {
        s_Next = now;
        return;
    }
    s_Next += FIELD_NS + sdlSoundAdjust();
    if (now > s_Next + LATE_NS || s_Next > now + LATE_NS) {
        s_Next = now;
    } else if (now < s_Next) {
        SDL_DelayPrecise(s_Next - now);
    }
}

static void title(const char *name)
{
    static const char *last;

    if (name != last) {
        char text[64];

        last = name;
        snprintf(text, sizeof(text), "Final Fantasy X (%s)", name);
        SDL_SetWindowTitle(s_Window, text);
    }
}

static void vsyncOnMain(void *arg)
{
    const Shown *shown = arg;

    title(shown->name);
    present(shown);
    events();
    pace();
}

void sdlWindowVsync(const FfxDisplayState *display, SdlPicture picture, const char *name)
{
    Shown shown = { display, picture, name };

    sdlCall(vsyncOnMain, &shown);
}

/* ---- input ---- */

static u8 axis(int value)      /* -32768 to 32767 -> 0 to 255 */
{
    return (u8)((value + 32768) >> 8);
}

static void padOnMain(void *arg)
{
    /* in the order of libpad's bits: L2 R2 L1 R1 triangle circle cross square select L3 R3 start up right down left */
    static const SDL_Scancode keys[16] = {
        SDL_SCANCODE_1, SDL_SCANCODE_3, SDL_SCANCODE_Q, SDL_SCANCODE_E, SDL_SCANCODE_V, SDL_SCANCODE_C, SDL_SCANCODE_X, SDL_SCANCODE_Z,
        SDL_SCANCODE_BACKSPACE, SDL_SCANCODE_F, SDL_SCANCODE_G, SDL_SCANCODE_RETURN, SDL_SCANCODE_UP, SDL_SCANCODE_RIGHT,
        SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT,
    };
    static const SDL_GamepadButton buttons[16] = {
        SDL_GAMEPAD_BUTTON_INVALID, SDL_GAMEPAD_BUTTON_INVALID, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,
        SDL_GAMEPAD_BUTTON_NORTH, SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_BACK,
        SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK, SDL_GAMEPAD_BUTTON_START, SDL_GAMEPAD_BUTTON_DPAD_UP,
        SDL_GAMEPAD_BUTTON_DPAD_RIGHT, SDL_GAMEPAD_BUTTON_DPAD_DOWN, SDL_GAMEPAD_BUTTON_DPAD_LEFT,
    };
    static const SDL_GamepadAxis axes[4] = { SDL_GAMEPAD_AXIS_RIGHTX, SDL_GAMEPAD_AXIS_RIGHTY, SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_LEFTY };
    static const SDL_Scancode sticks[4][2] = {
        { SDL_SCANCODE_J, SDL_SCANCODE_L }, { SDL_SCANCODE_I, SDL_SCANCODE_K }, { SDL_SCANCODE_A, SDL_SCANCODE_D },
        { SDL_SCANCODE_W, SDL_SCANCODE_S },
    };
    struct Pad { u16 *buttons; u8 *stick; } *pad = arg;
    const bool *down = SDL_GetKeyboardState(0);
    int i;

    for (i = 0; i < 16; i++) {
        if (down[keys[i]] || (s_Gamepad && buttons[i] != SDL_GAMEPAD_BUTTON_INVALID && SDL_GetGamepadButton(s_Gamepad, buttons[i]))) {
            *pad->buttons |= (u16)(1 << i);
        }
    }
    if (s_Gamepad && SDL_GetGamepadAxis(s_Gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 8192) {
        *pad->buttons |= 1;
    }
    if (s_Gamepad && SDL_GetGamepadAxis(s_Gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 8192) {
        *pad->buttons |= 2;
    }
    for (i = 0; i < 4; i++) {
        int value = s_Gamepad ? SDL_GetGamepadAxis(s_Gamepad, axes[i]) : 0;

        if (down[sticks[i][0]] != down[sticks[i][1]]) {
            pad->stick[i] = down[sticks[i][0]] ? 0 : 255;
        } else if (abs(value) > 6000) {      /* smaller: the stick at rest; a script's value stays */
            pad->stick[i] = axis(value);
        }
    }
}

void sdlPad(u16 *buttons, u8 stick[4])
{
    struct Pad { u16 *buttons; u8 *stick; } pad = { buttons, stick };

    if (s_Window) {
        sdlCall(padOnMain, &pad);
    }
}
