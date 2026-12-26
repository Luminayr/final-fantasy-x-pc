/* The link to the IO processor: modules, remote procedure calls to the sound driver, and transfers to its memory. */
#include "platform.h"
#include "backend.h"
#include "ffx/sif_command.h"
#include <string.h>

enum { NOWAIT = 1, ANSWER_LIMIT = 500 };      /* vertical blanks */

/* A call without waiting is complete at a vertical blank, or when the program asks, but not before the driver has answered */
typedef struct Pending {
    SifClientData *client;
    SifRpcEndFunc end;
    volatile void *arg;
} Pending;

static Pending s_Pending[8];
static int s_Transfers;

static int answered(u32 server, int wait)
{
    return !ffxSound->done || ffxSound->done(server, wait);
}

static void finish(Pending *p)
{
    SifRpcEndFunc end = p->end;

    p->client = 0;
    if (end) {
        end(p->arg);
    }
}

void ffxSifVsync(void)
{
    int i;

    ffxSound->vsync(ffxVsyncCount);
    for (i = 0; i < 8; i++) {
        if (s_Pending[i].client && answered(s_Pending[i].client->command, 0)) {
            finish(&s_Pending[i]);
        }
    }
}

void sceSifInitRpc(int mode)
{
    (void)mode;
}

int sceSifRebootIop(const char *image)
{
    ffxLog("reboot of the IO processor with %s", image);
    return 1;
}

int sceSifSyncIop(void)
{
    return 1;
}

/* All modules load except those for the hard disk. */
int sceSifLoadModule(const char *path, int size, const char *args)
{
    static const char *const absent[] = { "DEV9", "ATAD", "HDD", "PFS" };
    static int s_Id;
    u32 i;

    (void)size, (void)args;
    for (i = 0; i < 4; i++) {
        if (strstr(path, absent[i])) {
            ffxLog("module %s: no hard disk", path);
            return -1;
        }
    }
    ffxLog("module %s", path);
    return ++s_Id;
}

int sceSifBindRpc(SifClientData *client, u32 server, int mode)
{
    (void)mode;
    if (server != 0x1000 && server != 0x1001) {
        ffxLog("no server 0x%X on the IO processor", server);
    }
    client->command = server;
    client->serve = client;      /* anything but 0: the server exists */
    return 0;
}

int sceSifCheckStatRpc(SifClientData *client)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (s_Pending[i].client == client) {
            if (!answered(client->command, 1)) {
                ffxPoll();
                return 1;
            }
            finish(&s_Pending[i]);
        }
    }
    return 0;
}

int sceSifCallRpc(SifClientData *client, int command, int mode, void *send, int sendSize, void *receive, int receiveSize,
    SifRpcEndFunc end, volatile void *arg)
{
    int i;

    ffxSound->call(client->command, command, send, sendSize, receive, receiveSize);
    if (mode & NOWAIT) {
        for (i = 0; i < 8; i++) {
            if (!s_Pending[i].client) {
                s_Pending[i] = (Pending){ client, end, arg };
                return 0;
            }
        }
    }
    for (i = 0; !answered(client->command, 1); i++) {
        if (i == ANSWER_LIMIT) {
            ffxFatal("the sound driver does not answer command 0x%X of 0x%X", command, client->command);
        }
    }
    if (end) {
        end(arg);
    }
    return 0;
}

int sceSifSetDma(SifDmaTransfer *transfer, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        ffxSound->transfer(transfer[i].iopAddress, ffxDmaAddress(transfer[i].eeAddress), transfer[i].size);
    }
    s_Transfers = s_Transfers % 0x7FFF + 1;
    return s_Transfers;
}

/* Negative: complete */
int sceSifDmaStat(int id)
{
    (void)id;
    ffxPoll();
    return -1;
}
