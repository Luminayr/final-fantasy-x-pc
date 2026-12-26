/* main()'s stack while the game runs in a coroutine, see sdl_host.h. */
#include "sdl.h"

static HostCoro *s_Main, *s_Caller;
static void (*s_Game)(void), (*s_Fn)(void *);
static void *s_Arg;

static void body(void *arg)
{
    (void)arg;
    s_Game();
    ffxStop("the game returned");
}

int sdlRunning(void)
{
    return s_Main != 0;
}

void sdlCall(void (*fn)(void *arg), void *arg)
{
    if (!s_Main) {
        ffxFatal("sdlCall without sdlRun");
    }
    if (hostCoroSelf() == s_Main) {
        fn(arg);
        return;
    }
    s_Caller = hostCoroSelf();
    s_Fn = fn;
    s_Arg = arg;
    hostCoroSwitch(s_Main);
}

void sdlRun(void (*game)(void))
{
    s_Main = hostCoroSelf();
    s_Game = game;
    s_Caller = hostCoroCreate(body, 0);
    for (;;) {
        hostCoroSwitch(s_Caller);
        s_Fn(s_Arg);
    }
}
