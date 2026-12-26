/* Fills the variables of the game from the original executable. See docs/DATA.md. */
#include "ee_tables.h"
#include "file_source.h"
#include "ee_hw.h"
#include "vu0_math.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { FILE_BASE = 0xFF000, DATA_START = 0x300500, DATA_END = 0x57CB0C };      /* .data, .rodata, .lit4; .bss follows */

static const unsigned char s_Sha1[20] = {
    0xea, 0x64, 0x22, 0xdd, 0xfd, 0x80, 0x38, 0x36, 0x70, 0x1a, 0x38, 0xae, 0x3c, 0xc8, 0xcc, 0x64, 0x20, 0xa7, 0x03, 0x63,
};

/* Storage of the scratchpad and of the hardware registers and VU memories that the program can address */
#ifdef _WIN32
unsigned char ffxDevkitStorage[FFX_DEVKIT_SIZE + 0x3FFF];
unsigned char ffxScratchStorage[2 * FFX_SCRATCHPAD_SIZE - 1];
#else
_Alignas(0x4000) unsigned char ffxDevkit[FFX_DEVKIT_SIZE];
_Alignas(0x4000) unsigned char ffxScratchpad[FFX_SCRATCHPAD_SIZE];
#endif
_Alignas(64) unsigned char ffxRegisters[FFX_REGISTERS_SIZE];
Vu0Vec vu0_data_mem[256];      /* shared by VIF0, VU0 helpers and direct EE access */

static u32 rotl(u32 x, int n)
{
    return x << n | x >> (32 - n);
}

static void sha1Block(u32 h[5], const u8 *p)
{
    u32 w[80], a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
    int i;

    for (i = 0; i < 80; i++) {
        u32 f, k, t;

        w[i] = i < 16 ? (u32)p[i * 4] << 24 | p[i * 4 + 1] << 16 | p[i * 4 + 2] << 8 | p[i * 4 + 3]
                      : rotl(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        f = i < 20 ? (b & c) | (~b & d) : i < 40 || i >= 60 ? b ^ c ^ d : (b & c) | (b & d) | (c & d);
        k = i < 20 ? 0x5A827999 : i < 40 ? 0x6ED9EBA1 : i < 60 ? 0x8F1BBCDC : 0xCA62C1D6;
        t = rotl(a, 5) + f + e + k + w[i];
        e = d, d = c, c = rotl(b, 30), b = a, a = t;
    }
    h[0] += a, h[1] += b, h[2] += c, h[3] += d, h[4] += e;
}

static void sha1(const u8 *data, unsigned long long size, u8 out[20])
{
    u32 h[5] = { 0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0 };
    u8 tail[128] = { 0 };
    unsigned long long whole = size & ~63ull, i;
    u32 rest = (u32)(size - whole), end = rest < 56 ? 64 : 128;

    for (i = 0; i < whole; i += 64) {
        sha1Block(h, data + i);
    }
    memcpy(tail, data + whole, rest);
    tail[rest] = 0x80;
    for (i = 0; i < 8; i++) {
        tail[end - 1 - i] = (u8)(size * 8 >> i * 8);
    }
    for (i = 0; i < end; i += 64) {
        sha1Block(h, tail + i);
    }
    for (i = 0; i < 20; i++) {
        out[i] = (u8)(h[i / 4] >> (24 - i % 4 * 8));
    }
}

/* Offset in an array of `count` elements of a type, from one layout to the other; -1 if there is no member. */
static long long convertOffset(u32 type, u32 count, u32 offset, int toHost)
{
    const FfxType *t = &ffxTypes[type];
    u32 from = toHost ? t->ee : t->host, to = toHost ? t->host : t->ee;
    u32 index = offset / from, inside = offset % from, i;

    if (index >= count) {
        return -1;
    }
    if (type <= FFX_ADDRESS || inside == 0) {
        return (long long)index * to + inside;
    }
    for (i = t->field; i < t->field + t->fields; i++) {
        const FfxField *f = &ffxFields[i];
        u32 start = toHost ? f->ee : f->host;
        u32 size = f->count * (toHost ? ffxTypes[f->type].ee : ffxTypes[f->type].host);

        if (inside >= start && inside < start + size) {
            long long r = convertOffset(f->type, f->count, inside - start, toHost);

            return r < 0 ? r : (long long)index * to + (toHost ? f->host : f->ee) + r;
        }
    }
    return -1;
}

static const FfxObject *findObject(u32 key, int byHost)
{
    u32 low = 0, high = ffxObjectCount;

    while (low < high) {      /* both columns ascend */
        u32 middle = (low + high) / 2;

        if ((byHost ? ffxObjectTable[middle].host : ffxObjectTable[middle].ee) <= key) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low ? &ffxObjectTable[low - 1] : 0;
}

/* Functions by both addresses. Each table is small enough to be built again when an effect overlay comes into memory. */
enum { FUNCTIONS = 1 << 15, CODE = 0x100000, CODE_END = 0x300000 };
static const FfxFunction *s_ByHost[FUNCTIONS];                  /* open hash table */
static const FfxFunction *s_ByAddress[(CODE_END - CODE) / 4];
static int s_FunctionsReady;

static const FfxFunction **functionSlot(const void *host)
{
    u32 i = (u32)(((unsigned long long)(uptr)host >> 2) * 0x9E3779B97F4A7C15ull >> 49);

    while (s_ByHost[i] && (const void *)(uptr)s_ByHost[i]->host != host) {
        i = (i + 1) % FUNCTIONS;
    }
    return &s_ByHost[i];
}

void ffxAddFunctions(const FfxFunction *functions, u32 count)
{
    u32 i;

    for (i = 0; i < count; i++) {
        const FfxFunction **slot = functionSlot((const void *)(uptr)functions[i].host);
        u32 at = functions[i].ee - CODE;

        if (!*slot) {
            *slot = &functions[i];
        }
        if (at < CODE_END - CODE && !(at & 3) && !s_ByAddress[at / 4]) {
            s_ByAddress[at / 4] = &functions[i];
        }
    }
}

void ffxResetFunctions(void)
{
    s_FunctionsReady = 1;
    memset(s_ByHost, 0, sizeof(s_ByHost));
    ffxAddFunctions(ffxFunctions, ffxFunctionCount);
}

static const FfxFunction *findFunction(u32 address)
{
    if (!s_FunctionsReady) {
        ffxResetFunctions();
    }
    return address - CODE < CODE_END - CODE && !(address & 3) ? s_ByAddress[(address - CODE) / 4] : 0;
}

void *ffxHostAddress(u32 address)
{
    const FfxObject *o = findObject(address, 0);
    const FfxFunction *f;

    if (address < CODE_END) {
        f = findFunction(address);
        return f ? (void *)(uptr)f->host : address ? ffxImage + address : 0;
    }
    if (o && address - o->ee < o->count * ffxTypes[o->type].ee) {
        long long offset = convertOffset(o->type, o->count, address - o->ee, 1);

        if (offset < 0) {
            fprintf(stderr, "ffx: address 0x%X is in no member of the object at 0x%X\n", address, o->ee);
            abort();
        }
        return ffxObjects + o->host + offset;
    }
    if (address - FFX_IMAGE_SIZE < FFX_DEVKIT_SIZE) {
        return ffxDevkit + (address - FFX_IMAGE_SIZE);
    }
    if (address - FFX_SCRATCHPAD < FFX_SCRATCHPAD_SIZE) {
        return ffxScratchpad + (address - FFX_SCRATCHPAD);
    }
    if (ffxRegister(address)) {
        return ffxRegister(address);
    }
    return address < FFX_IMAGE_SIZE ? ffxImage + address : (void *)(uptr)address;
}

/* 0x1000xxxx: timers, IPU, GIF, VIF, DMA; 0x1100xxxx: VU memories; 0x1200xxxx: GS */
void *ffxRegister(u32 address)
{
    u32 block = (address >> 16) - 0x1000;

    if (address - 0x11004000u < sizeof(vu0_data_mem)) {
        return (u8 *)vu0_data_mem + (address - 0x11004000u);
    }
    return block <= 0x200 && !(block & 0xFF) ? ffxRegisters + ((block >> 8) << 16) + (address & 0xFFFF) : 0;
}

int ffxFindEeAddress(const void *pointer, u32 *address)
{
    uptr p = (uptr)pointer;

    if (p - (uptr)ffxImage < FFX_IMAGE_SIZE) {
        *address = (u32)(p - (uptr)ffxImage);
        return 1;
    }
    if (p - (uptr)ffxDevkit < FFX_DEVKIT_SIZE) {
        *address = (u32)(p - (uptr)ffxDevkit) + FFX_IMAGE_SIZE;
        return 1;
    }
    if (p - (uptr)ffxScratchpad < FFX_SCRATCHPAD_SIZE) {
        *address = (u32)(p - (uptr)ffxScratchpad) + FFX_SCRATCHPAD;
        return 1;
    }
    if (p - (uptr)vu0_data_mem < sizeof(vu0_data_mem)) {
        *address = 0x11004000u + (u32)(p - (uptr)vu0_data_mem);
        return 1;
    }
    if (p - (uptr)ffxRegisters < FFX_REGISTERS_SIZE) {
        u32 at = (u32)(p - (uptr)ffxRegisters);

        *address = 0x10000000 + ((at >> 16) << 24) + (at & 0xFFFF);
        return 1;
    }
    if (p - (uptr)ffxObjects < ffxObjectBytes) {
        u32 at = (u32)(p - (uptr)ffxObjects);
        const FfxObject *o = findObject(at, 1);
        long long offset = convertOffset(o->type, o->count, at - o->host, 0);

        if (offset >= 0) {
            *address = o->ee + (u32)offset;
            return 1;
        }
    }
    if (!s_FunctionsReady) {
        ffxResetFunctions();
    }
    if (*functionSlot(pointer)) {
        *address = (*functionSlot(pointer))->ee;
        return 1;
    }
    if (p - (uptr)ffxScratchpad == FFX_SCRATCHPAD_SIZE) {      /* its end. Another object may begin there, so this comes last */
        *address = FFX_SCRATCHPAD + FFX_SCRATCHPAD_SIZE;
        return 1;
    }
    *address = (u32)p;
    return p >> 32 == 0;
}

u32 ffxEeAddress(const void *pointer)
{
    u32 address;

    if (!ffxFindEeAddress(pointer, &address)) {
        fprintf(stderr, "ffx: %p has no 32-bit address\n", pointer);
        abort();
    }
    return address;
}

static void convert(u8 *host, const u8 *ee, u32 type, u32 count)
{
    const FfxType *t = &ffxTypes[type];
    u32 i, j;

    if (type == FFX_BYTES) {
        memcpy(host, ee, count);
        return;
    }
    for (i = 0; i < count; i++, host += t->host, ee += t->ee) {
        if (type == FFX_ADDRESS) {
            u32 word;
            void *p;

            memcpy(&word, ee, 4);
            /* a small value is a number that the code keeps in a pointer or in a union with one */
            p = word < 0x100000 ? (void *)(uptr)word : ffxHostAddress(word);
            memcpy(host, &p, sizeof(p));
        } else {
            for (j = t->field; j < t->field + t->fields; j++) {
                convert(host + ffxFields[j].host, ee + ffxFields[j].ee, ffxFields[j].type, ffxFields[j].count);
            }
        }
    }
}

const char *ffxLoadExecutable(const void *file, unsigned long long size)
{
    const u8 *data = file;
    u8 digest[20];
    u32 at = DATA_START, i;

    sha1(data, size, digest);
    if (memcmp(digest, s_Sha1, 20) != 0) {
        return "this is not the executable SCES_504.90 of the PAL version";
    }
    memset(ffxImage + DATA_START, 0, 0x795368 - DATA_START);
    memset(ffxObjects, 0, ffxObjectBytes);
    for (i = 0; i <= ffxObjectCount; i++) {
        const FfxObject *o = &ffxObjectTable[i];
        u32 start = i < ffxObjectCount && o->ee < DATA_END ? o->ee : DATA_END;

        if (start > at) {      /* the space between converted objects */
            memcpy(ffxImage + at, data + at - FILE_BASE, start - at);
            ffxExecutableData(ffxImage + at, start - at, at - FILE_BASE);
        }
        if (start == DATA_END) {
            break;
        }
        convert(ffxObjects + o->host, data + o->ee - FILE_BASE, o->type, o->count);
        at = o->ee + o->count * ffxTypes[o->type].ee;
    }
    return 0;
}

const char *ffxLoadExecutableFile(const char *path)
{
    FILE *f = fopen(path, "rb");
    const char *error = "cannot read the executable";
    long size;
    void *data;

    if (!f) {
        return error;
    }
    if (fseek(f, 0, SEEK_END) == 0 && (size = ftell(f)) > 0 && (data = malloc(size)) != 0) {
        rewind(f);
        if (fread(data, 1, size, f) == (size_t)size) {
            error = ffxLoadExecutable(data, size);
        }
        free(data);
    }
    fclose(f);
    return error;
}
