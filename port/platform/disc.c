/* The disc: an image file with sectors of 2048 bytes. Most of the game's data lies outside the ISO 9660 file system and is
 * read by sector number, so a folder with the extracted files cannot replace the image. */
#define _FILE_OFFSET_BITS 64
#define _POSIX_C_SOURCE 200112L
#include "platform.h"
#include "host.h"
#include "mods.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

static FILE *s_File;

static int seek(FILE *f, unsigned long long offset)
{
#ifdef _WIN32
    return _fseeki64(f, offset, SEEK_SET);
#else
    return fseeko(f, (off_t)offset, SEEK_SET);
#endif
}

int ffxDiscRead(u32 sector, u32 count, void *buffer)
{
    int mod = ffxModDiscReadSectors(sector, count, buffer);

    if (mod != 0) {
        return mod > 0 ? 0 : -1;
    }
    if (!s_File || seek(s_File, (unsigned long long)sector * DISC_SECTOR) != 0) {
        return -1;
    }
    return fread(buffer, DISC_SECTOR, count, s_File) == count ? 0 : -1;
}

static int openImage(const char *path)
{
    u8 volume[DISC_SECTOR];

    if (s_File) {
        fclose(s_File);
    }
    s_File = fopen(path, "rb");
    if (s_File && ffxDiscRead(16, 1, volume) == 0 && memcmp(volume, "\1CD001", 6) == 0) {
        return 0;
    }
    if (s_File) {
        fclose(s_File);
        s_File = 0;
    }
    return -1;
}

static void tryImage(void *folder, const char *name)
{
    size_t n = strlen(name);
    char path[2048];

    if (!s_File && n > 4 && name[n - 4] == '.' &&
        tolower((unsigned char)name[n - 3]) == 'i' &&
        tolower((unsigned char)name[n - 2]) == 's' &&
        tolower((unsigned char)name[n - 1]) == 'o') {
        if ((size_t)snprintf(path, sizeof(path), "%s/%s", (const char *)folder, name) >= sizeof(path)) {
            return;
        }
        if (openImage(path) == 0) {
            u32 sec, sz;
            if (ffxDiscFindExecutable(0, 0, &sec, &sz, 0) != 0) {
                fclose(s_File);
                s_File = 0;
            }
        }
    }
}

/* An image, or a folder that contains one */
int ffxDiscOpen(const char *path)
{
    if (hostIsDirectory(path)) {
        hostListDirectory(path, tryImage, (void *)path);
        return s_File ? 0 : -1;
    }
    return openImage(path);
}

/* Looks into another image without changing the one in use */
int ffxDiscCheck(const char *path)
{
    FILE *used = s_File;
    u32 sector, size;
    int result = 1;

    s_File = 0;
    if (ffxDiscOpen(path) == 0) {
        result = ffxDiscFindExecutable(0, 0, &sector, &size, 0) == 0 ? 0 : 2;
        fclose(s_File);
    }
    s_File = used;
    return result;
}

int ffxDiscFindExecutable(char *pathOut, size_t pathCap, u32 *sector, u32 *size, const FfxRegion **regionOut)
{
    u32 cnfSector, cnfSize;
    int i;

    if (ffxDiscFind("cdrom0:\\SYSTEM.CNF;1", &cnfSector, &cnfSize) == 0 && cnfSize > 0 && cnfSize <= DISC_SECTOR) {
        u8 buf[DISC_SECTOR];
        char bootPath[256];

        if (ffxDiscRead(cnfSector, 1, buf) == 0) {
            const FfxRegion *region = ffxRegionDetectSystemCnf((const char *)buf, cnfSize, bootPath, sizeof(bootPath));

            if (region && ffxDiscFind(bootPath, sector, size) == 0) {
                if (pathOut && pathCap > 0) {
                    snprintf(pathOut, pathCap, "%s", bootPath);
                }
                if (regionOut) {
                    *regionOut = region;
                }
                return 0;
            }
        }
    }
    for (i = 0; i < FFX_REGION_COUNT; i++) {
        const FfxRegion *region = &ffxRegions[i];

        if (ffxDiscFind(region->bootPath, sector, size) == 0) {
            if (pathOut && pathCap > 0) {
                snprintf(pathOut, pathCap, "%s", region->bootPath);
            }
            if (regionOut) {
                *regionOut = region;
            }
            return 0;
        }
    }
    return -1;
}

static u32 word(const u8 *p)
{
    return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24;
}

/* Compares a name on the disc with the next part of a path, which ends at a separator. Versions (;1) do not count. */
static int sameName(const char *name, u32 size, const char *part)
{
    u32 i;

    for (i = 0; i < size && name[i] != ';'; i++) {
        if (toupper((u8)name[i]) != toupper((u8)part[i])) {
            return 0;
        }
    }
    return part[i] == 0 || part[i] == ';' || part[i] == '/' || part[i] == '\\';
}

int ffxDiscFind(const char *path, u32 *sector, u32 *size)
{
    u8 data[DISC_SECTOR];
    const char *colon = strchr(path, ':');
    u32 at, left, i;

    if (ffxDiscRead(16, 1, data) != 0) {
        return -1;
    }
    at = word(data + 156 + 2);
    left = word(data + 156 + 10);
    path = colon ? colon + 1 : path;
    for (;;) {
        int found = 0;

        path += strspn(path, "/\\");
        for (; left && !found; left = left > DISC_SECTOR ? left - DISC_SECTOR : 0, at++) {
            if (ffxDiscRead(at, 1, data) != 0) {
                return -1;
            }
            for (i = 0; i < DISC_SECTOR && data[i]; i += data[i]) {
                u32 recLen = data[i];
                if (recLen < 33 || i + recLen > DISC_SECTOR || 33u + data[i + 32] > recLen) {
                    break;
                }
                if (sameName((const char *)data + i + 33, data[i + 32], path)) {
                    *sector = word(data + i + 2);
                    *size = word(data + i + 10);
                    found = data[i + 25] & 2 ? 2 : 1;
                    break;
                }
            }
        }
        if (!found) {
            return -1;
        }
        path += strcspn(path, "/\\");
        if (!*path) {
            return 0;
        }
        if (found != 2) {
            return -1;
        }
        at = *sector;
        left = *size;
    }
}
