/* The file functions of the IO processor. Files of the disc's file system can be read; there is no hard disk and no debug host. */
#include "platform.h"
#include <string.h>

enum { MAX_FILES = 16, NO_DEVICE = -19, NO_FILE = -2, BAD_FILE = -9 };

typedef struct File {
    int open;
    u32 sector, size, position;
} File;

static File s_Files[MAX_FILES];

static int isDisc(const char *path)
{
    return strncmp(path, "cdrom0:", 7) == 0;
}

static int absent(const char *function, const char *path)
{
    if (strncmp(path, "host", 4) == 0) {
        FFX_STUB("host0:", "there is no debug host");
    } else {
        FFX_STUB("hdd0: and pfs0:", "there is no hard disk");
    }
    (void)function;
    return NO_DEVICE;
}

static File *file(int fd)
{
    return fd >= 3 && fd < 3 + MAX_FILES && s_Files[fd - 3].open ? &s_Files[fd - 3] : 0;
}

int sceOpen(const char *path, int flags, ...)
{
    u32 sector, size;
    int i;

    (void)flags;
    if (!isDisc(path)) {
        return absent("sceOpen", path);
    }
    if (ffxDiscFind(path, &sector, &size) != 0) {
        ffxLog("sceOpen: %s is not on the disc", path);
        return NO_FILE;
    }
    for (i = 0; i < MAX_FILES; i++) {
        if (!s_Files[i].open) {
            s_Files[i] = (File){ 1, sector, size, 0 };
            return i + 3;
        }
    }
    return -24;
}

int sceClose(int fd)
{
    File *f = file(fd);

    if (!f) {
        return BAD_FILE;
    }
    f->open = 0;
    return 0;
}

int sceRead(int fd, void *buffer, int size)
{
    File *f = file(fd);
    u8 sector[DISC_SECTOR];
    int done = 0;

    if (!f) {
        return BAD_FILE;
    }
    while (done < size && f->position < f->size) {
        u32 inside = f->position % DISC_SECTOR, n = DISC_SECTOR - inside;

        n = n < (u32)(size - done) ? n : (u32)(size - done);
        n = n < f->size - f->position ? n : f->size - f->position;
        if (ffxDiscRead(f->sector + f->position / DISC_SECTOR, 1, sector) != 0) {
            return -5;
        }
        memcpy((u8 *)buffer + done, sector + inside, n);
        done += n;
        f->position += n;
    }
    return done;
}

long long sceLseek64(int fd, long long offset, int whence)
{
    File *f = file(fd);

    if (!f) {
        return BAD_FILE;
    }
    f->position = (u32)(offset + (whence == 1 ? f->position : whence == 2 ? f->size : 0));
    return f->position;
}

int sceLseek(int fd, int offset, int whence)
{
    return (int)sceLseek64(fd, offset, whence);
}

int sceWrite(int fd, const void *data, int size)
{
    (void)data, (void)size;
    return file(fd) ? -30 : BAD_FILE;
}

int sceIoctl(int fd, int command, void *data)
{
    (void)command, (void)data;
    return file(fd) ? -25 : BAD_FILE;
}

int sceIoctl2(int fd, int command, void *in, u32 inSize, void *out, u32 outSize)
{
    (void)command, (void)in, (void)inSize, (void)out, (void)outSize;
    return file(fd) ? -25 : BAD_FILE;
}

int sceGetstat(const char *path, void *status)
{
    (void)status;
    return absent("sceGetstat", path);
}

int sceDopen(const char *path)
{
    return absent("sceDopen", path);
}

int sceDread(int fd, void *entry)
{
    (void)fd, (void)entry;
    return BAD_FILE;
}

int sceDclose(int fd)
{
    (void)fd;
    return BAD_FILE;
}

int sceRemove(const char *path)
{
    return absent("sceRemove", path);
}

int sceMount(const char *device, const char *path, int flag, void *arg, int size)
{
    (void)device, (void)flag, (void)arg, (void)size;
    return absent("sceMount", path);
}

int sceUmount(const char *device)
{
    return absent("sceUmount", device);
}

int sceFormat(const char *device, const char *path, void *arg, int size)
{
    (void)path, (void)arg, (void)size;
    return absent("sceFormat", device);
}

int sceDevctl(const char *device, int command, void *in, int inSize, void *out, int outSize)
{
    (void)command, (void)in, (void)inSize, (void)out, (void)outSize;
    ffxPoll();
    return absent("sceDevctl", device);
}

int sceSync(const char *device, int flag)
{
    (void)flag;
    return absent("sceSync", device);
}

int sceFsReset(void)
{
    return 0;
}
