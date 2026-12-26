/* The game makes 960 stereo frames per vertical blank. The device has its own clock. Slowly adjust the wait in window.c
 * to keep about five vertical blanks queued before the next write, without changing the pitch or the emulated time. */
#include "sdl.h"

enum { RATE = 48000, FRAME = 4, STOCK = 5 * RATE / 50 * FRAME, TOO_MUCH = RATE / 5 * FRAME };

typedef struct Samples {
    const s16 *data;
    u32 count;
} Samples;

static int s_Adjust, s_Min = TOO_MUCH, s_Max;
static unsigned s_Writes, s_Empty, s_Dropped;

int sdlSoundAdjust(void)
{
    return s_Adjust;
}

void sdlSoundReport(void)
{
    if (s_Writes) {
        ffxLog("audio: %u writes, %u underruns, %u drops, queued before write %d..%d frames",
               s_Writes, s_Empty, s_Dropped, s_Min / FRAME, s_Max / FRAME);
    }
}

static void soundOnMain(void *arg)
{
    static const SDL_AudioSpec spec = { SDL_AUDIO_S16, 2, RATE };
    static const u8 silence[STOCK];
    static SDL_AudioStream *stream;
    static int failed, stalled;
    const Samples *samples = arg;
    int waiting, correction;

    if (failed) {
        return;
    }
    if (!stream) {
        if (SDL_InitSubSystem(SDL_INIT_AUDIO)) {
            stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, 0, 0);
        }
        if (!stream) {
            goto error;
        }
        ffxLog("audio: %s, %d Hz stereo", SDL_GetCurrentAudioDriver(), RATE);
    }
    waiting = SDL_GetAudioStreamQueued(stream);
    /* A delayed device callback can push a whole block over the limit. Give the
     * device up to two fields to drain it, once per stall. Do not spend the
     * following fields catching up with this wait. */
    if (waiting > TOO_MUCH && !stalled && !sdlFastForward()) {
        Uint64 start = SDL_GetTicks();

        do {
            SDL_Delay(1);
            waiting = SDL_GetAudioStreamQueued(stream);
        } while (waiting > TOO_MUCH && SDL_GetTicks() - start < 40);
        stalled = waiting > TOO_MUCH;
        sdlRestartClock();
    }
    if (waiting < 0) {
        goto error;
    }
    if (waiting > TOO_MUCH) {      /* fast forward or a device that has stopped */
        s_Dropped++;
        return;
    }
    stalled = 0;
    if (!waiting) {
        if (s_Writes) {
            s_Empty++;
            ffxLog("audio: output queue ran empty");
        }
        if (!SDL_PutAudioStreamData(stream, silence, STOCK)) {
            goto error;
        }
        /* Opening the device can take many fields. Do not try to catch up with the time spent there. */
        sdlRestartClock();
        waiting = STOCK;
    }
    if (!SDL_PutAudioStreamData(stream, samples->data, (int)(samples->count * FRAME)) ||
        (!s_Writes && !SDL_ResumeAudioStreamDevice(stream))) {
        goto error;
    }
    s_Writes++;
    if (ffxOptions.traceSound && ffxVsyncCount >= ffxOptions.traceSound && (s_Writes % 250 == 0 || waiting > s_Max)) {
        ffxLog("audio: %d frames queued before write", waiting / FRAME);
    }
    s_Min = waiting < s_Min ? waiting : s_Min;
    s_Max = waiting > s_Max ? waiting : s_Max;

    /* Normally stay within 1% of the field rate. A slow device (including a virtual audio
     * driver) can fall behind by more than that. Above 140 ms, drain the excess over
     * 8 fields before the 200 ms limit starts discarding whole blocks. */
    correction = (int)((s64)(waiting - STOCK) * 1000000000 / (64 * RATE * FRAME));
    correction = correction < -200000 ? -200000 : correction > 200000 ? 200000 : correction;
    if (waiting > STOCK + 2 * RATE / 50 * FRAME) {
        int excess = waiting - STOCK - 2 * RATE / 50 * FRAME;

        correction += (int)((s64)excess * 1000000000 / (8 * RATE * FRAME));
    }
    s_Adjust += (correction - s_Adjust) / 8;
    return;

error:
    ffxLog("no sound output: %s", SDL_GetError());
    if (stream) {
        SDL_DestroyAudioStream(stream);
    }
    s_Adjust = 0;
    failed = 1;
}

void sdlSound(const s16 *data, u32 count)
{
    Samples samples = { data, count };

    if (count) {
        sdlCall(soundOnMain, &samples);
    }
}
