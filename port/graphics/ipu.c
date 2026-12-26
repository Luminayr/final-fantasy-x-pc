/* The image processing unit: parts of an MPEG-2 decoder. The program reads macroblock types and motion vectors (VDEC), lets the
 * unit decode the blocks of a macroblock (BDEC: variable length codes, dequantisation, inverse DCT), adds the motion
 * compensation itself, and sends the finished picture through a colour conversion (CSC).
 * Codes and formulas are those of ISO/IEC 13818-2; the numbers of its tables are given at each table. */
#include "gs.h"
#include "../platform/platform.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { BCLR, IDEC, BDEC, VDEC, FDEC, SETIQ, SETVQ, CSC, PACK, SETTH };
enum { ERROR_CODE = 0x4000, START_CODE = 0x8000 };      /* bits of IPU_CTRL: ECD, SCD */
enum { NOTHING = -1, ESCAPE = 0xFFFF, END_OF_BLOCK = 0xFFFE };

/* ---- the input ---- */

static u8 *s_Input;
static u32 s_InputSize, s_InputRoom;
static u32 s_At;                       /* in bits */

void ipuInput(const void *data, u32 quadwords)
{
    u32 bytes = quadwords * 16, used = s_At / 8 & ~15u;

    if (used) {
        memmove(s_Input, s_Input + used, s_InputSize - used);
        s_InputSize -= used;
        s_At -= used * 8;
    }
    if (s_InputSize + bytes > s_InputRoom) {
        s_InputRoom = (s_InputSize + bytes) * 2;
        s_Input = realloc(s_Input, s_InputRoom);
        if (!s_Input) {
            ffxFatal("out of memory");
        }
    }
    memcpy(s_Input + s_InputSize, data, bytes);
    s_InputSize += bytes;
}

static u32 left(void)
{
    return s_InputSize * 8 - s_At;
}

static u32 peek(u32 bits)              /* up to 25; behind the end of the data come zeros */
{
    u32 value = 0, i, byte = s_At / 8;

    for (i = 0; i < 4; i++) {
        value = value << 8 | (byte + i < s_InputSize ? s_Input[byte + i] : 0);
    }
    return bits ? value << s_At % 8 >> (32 - bits) : 0;
}

static void skip(u32 bits)
{
    s_At = bits < left() ? s_At + bits : s_InputSize * 8;
}

static u32 take(u32 bits)
{
    u32 value = peek(bits);

    skip(bits);
    return value;
}

/* ---- the output ---- */

static u8 *s_To;                       /* where a transfer waits for data */
static u32 s_ToBytes;
static u8 *s_Output;                   /* data that waits for a transfer */
static u32 s_OutputSize, s_OutputRoom;

static void send(const void *data, u32 bytes)
{
    u32 n = bytes < s_ToBytes ? bytes : s_ToBytes;

    if (n) {
        memcpy(s_To, data, n);
        s_To += n;
        s_ToBytes -= n;
        data = (const u8 *)data + n;
        bytes -= n;
    }
    if (bytes) {
        if (s_OutputSize + bytes > s_OutputRoom) {
            s_OutputRoom = (s_OutputSize + bytes) * 2;
            s_Output = realloc(s_Output, s_OutputRoom);
            if (!s_Output) {
                ffxFatal("out of memory");
            }
        }
        memcpy(s_Output + s_OutputSize, data, bytes);
        s_OutputSize += bytes;
    }
}

void ipuOutput(void *data, u32 quadwords)
{
    u32 n = quadwords * 16 < s_OutputSize ? quadwords * 16 : s_OutputSize;

    memcpy(data, s_Output, n);
    memmove(s_Output, s_Output + n, s_OutputSize - n);
    s_OutputSize -= n;
    s_To = (u8 *)data + n;
    s_ToBytes = quadwords * 16 - n;
}

/* ---- variable length codes ---- */

typedef struct Code {
    const char *bits;
    int value;
} Code;

typedef struct Table {                 /* indexed by the next `width` bits */
    u32 width;
    struct { s32 value; u8 length; } *entries;
} Table;

static Table s_Increment, s_Pattern, s_Motion, s_LumaSize, s_ChromaSize, s_Zero, s_One;

/* B-1 macroblock_address_increment; 34: stuffing, 35: escape */
static const Code c_Increment[] = {
    { "1", 1 }, { "011", 2 }, { "010", 3 }, { "0011", 4 }, { "0010", 5 }, { "00011", 6 }, { "00010", 7 }, { "0000111", 8 },
    { "0000110", 9 }, { "00001011", 10 }, { "00001010", 11 }, { "00001001", 12 }, { "00001000", 13 }, { "00000111", 14 },
    { "00000110", 15 }, { "0000010111", 16 }, { "0000010110", 17 }, { "0000010101", 18 }, { "0000010100", 19 }, { "0000010011", 20 },
    { "0000010010", 21 }, { "00000100011", 22 }, { "00000100010", 23 }, { "00000100001", 24 }, { "00000100000", 25 },
    { "00000011111", 26 }, { "00000011110", 27 }, { "00000011101", 28 }, { "00000011100", 29 }, { "00000011011", 30 },
    { "00000011010", 31 }, { "00000011001", 32 }, { "00000011000", 33 }, { "00000001111", 34 }, { "00000001000", 35 }, { 0, 0 },
};

/* B-9 coded_block_pattern */
static const Code c_Pattern[] = {
    { "111", 60 }, { "1101", 4 }, { "1100", 8 }, { "1011", 16 }, { "1010", 32 }, { "10011", 12 }, { "10010", 48 }, { "10001", 20 },
    { "10000", 40 }, { "01111", 28 }, { "01110", 44 }, { "01101", 52 }, { "01100", 56 }, { "01011", 1 }, { "01010", 61 },
    { "01001", 2 }, { "01000", 62 }, { "001111", 24 }, { "001110", 36 }, { "001101", 3 }, { "001100", 63 }, { "0010111", 5 },
    { "0010110", 9 }, { "0010101", 17 }, { "0010100", 33 }, { "0010011", 6 }, { "0010010", 10 }, { "0010001", 18 }, { "0010000", 34 },
    { "00011111", 7 }, { "00011110", 11 }, { "00011101", 19 }, { "00011100", 35 }, { "00011011", 13 }, { "00011010", 49 },
    { "00011001", 21 }, { "00011000", 41 }, { "00010111", 14 }, { "00010110", 50 }, { "00010101", 22 }, { "00010100", 42 },
    { "00010011", 15 }, { "00010010", 51 }, { "00010001", 23 }, { "00010000", 43 }, { "00001111", 25 }, { "00001110", 37 },
    { "00001101", 26 }, { "00001100", 38 }, { "00001011", 29 }, { "00001010", 45 }, { "00001001", 53 }, { "00001000", 57 },
    { "00000111", 30 }, { "00000110", 46 }, { "00000101", 54 }, { "00000100", 58 }, { "000000111", 31 }, { "000000110", 47 },
    { "000000101", 55 }, { "000000100", 59 }, { "000000011", 27 }, { "000000010", 39 }, { "000000001", 0 }, { 0, 0 },
};

/* B-10 motion_code without the sign that follows if it is not 0 */
static const Code c_Motion[] = {
    { "1", 0 }, { "01", 1 }, { "001", 2 }, { "0001", 3 }, { "000011", 4 }, { "0000101", 5 }, { "0000100", 6 }, { "0000011", 7 },
    { "000001011", 8 }, { "000001010", 9 }, { "000001001", 10 }, { "0000010001", 11 }, { "0000010000", 12 }, { "0000001111", 13 },
    { "0000001110", 14 }, { "0000001101", 15 }, { "0000001100", 16 }, { 0, 0 },
};

/* B-12, B-13 dct_dc_size */
static const Code c_LumaSize[] = {
    { "100", 0 }, { "00", 1 }, { "01", 2 }, { "101", 3 }, { "110", 4 }, { "1110", 5 }, { "11110", 6 }, { "111110", 7 },
    { "1111110", 8 }, { "11111110", 9 }, { "111111110", 10 }, { "111111111", 11 }, { 0, 0 },
};
static const Code c_ChromaSize[] = {
    { "00", 0 }, { "01", 1 }, { "10", 2 }, { "110", 3 }, { "1110", 4 }, { "11110", 5 }, { "111110", 6 }, { "1111110", 7 },
    { "11111110", 8 }, { "111111110", 9 }, { "1111111110", 10 }, { "1111111111", 11 }, { 0, 0 },
};

#define RL(run, level) ((run) << 8 | (level))
/* B-14 DCT coefficients, table zero, without the sign. The first coefficient of a block has "1" for 0/1, see readBlock. */
static const Code c_Zero[] = {
    { "10", END_OF_BLOCK }, { "11", RL(0, 1) }, { "011", RL(1, 1) }, { "0100", RL(0, 2) }, { "0101", RL(2, 1) }, { "00101", RL(0, 3) },
    { "00111", RL(3, 1) }, { "00110", RL(4, 1) }, { "000110", RL(1, 2) }, { "000111", RL(5, 1) }, { "000101", RL(6, 1) },
    { "000100", RL(7, 1) }, { "0000110", RL(0, 4) }, { "0000100", RL(2, 2) }, { "0000111", RL(8, 1) }, { "0000101", RL(9, 1) },
    { "000001", ESCAPE }, { "00100110", RL(0, 5) }, { "00100001", RL(0, 6) }, { "00100101", RL(1, 3) }, { "00100100", RL(3, 2) },
    { "00100111", RL(10, 1) }, { "00100011", RL(11, 1) }, { "00100010", RL(12, 1) }, { "00100000", RL(13, 1) },
    { "0000001010", RL(0, 7) }, { "0000001100", RL(1, 4) }, { "0000001011", RL(2, 3) }, { "0000001111", RL(4, 2) },
    { "0000001001", RL(5, 2) }, { "0000001110", RL(14, 1) }, { "0000001101", RL(15, 1) }, { "0000001000", RL(16, 1) },
    { "000000011101", RL(0, 8) }, { "000000011000", RL(0, 9) }, { "000000010011", RL(0, 10) }, { "000000010000", RL(0, 11) },
    { "000000011011", RL(1, 5) }, { "000000010100", RL(2, 4) }, { "0000000011010", RL(0, 12) }, { "0000000011001", RL(0, 13) },
    { "0000000011000", RL(0, 14) }, { "0000000010111", RL(0, 15) }, { 0, 0 },
};

/* B-15 DCT coefficients, table one */
static const Code c_One[] = {
    { "0110", END_OF_BLOCK }, { "10", RL(0, 1) }, { "010", RL(1, 1) }, { "110", RL(0, 2) }, { "00101", RL(2, 1) }, { "0111", RL(0, 3) },
    { "00111", RL(3, 1) }, { "000110", RL(4, 1) }, { "00110", RL(1, 2) }, { "000111", RL(5, 1) }, { "0000110", RL(6, 1) },
    { "0000100", RL(7, 1) }, { "11100", RL(0, 4) }, { "0000111", RL(2, 2) }, { "0000101", RL(8, 1) }, { "1111000", RL(9, 1) },
    { "000001", ESCAPE }, { "11101", RL(0, 5) }, { "000101", RL(0, 6) }, { "1111001", RL(1, 3) }, { "00100110", RL(3, 2) },
    { "1111010", RL(10, 1) }, { "00100001", RL(11, 1) }, { "00100101", RL(12, 1) }, { "00100100", RL(13, 1) }, { "000100", RL(0, 7) },
    { "00100111", RL(1, 4) }, { "11111100", RL(2, 3) }, { "11111101", RL(4, 2) }, { "000000100", RL(5, 2) }, { "000000101", RL(14, 1) },
    { "000000111", RL(15, 1) }, { "0000001101", RL(16, 1) }, { "1111011", RL(0, 8) }, { "1111100", RL(0, 9) }, { "00100011", RL(0, 10) },
    { "00100010", RL(0, 11) }, { "00100000", RL(1, 5) }, { "0000001100", RL(2, 4) }, { "11111010", RL(0, 12) }, { "11111011", RL(0, 13) },
    { "11111110", RL(0, 14) }, { "11111111", RL(0, 15) }, { 0, 0 },
};

/* The rest of both tables is the same */
static const Code c_Both[] = {
    { "000000011100", RL(3, 3) }, { "000000010010", RL(4, 3) }, { "000000011110", RL(6, 2) }, { "000000010101", RL(7, 2) },
    { "000000010001", RL(8, 2) }, { "000000011111", RL(17, 1) }, { "000000011010", RL(18, 1) }, { "000000011001", RL(19, 1) },
    { "000000010111", RL(20, 1) }, { "000000010110", RL(21, 1) }, { "0000000010110", RL(1, 6) }, { "0000000010101", RL(1, 7) },
    { "0000000010100", RL(2, 5) }, { "0000000010011", RL(3, 4) }, { "0000000010010", RL(5, 3) }, { "0000000010001", RL(9, 2) },
    { "0000000010000", RL(10, 2) }, { "0000000011111", RL(22, 1) }, { "0000000011110", RL(23, 1) }, { "0000000011101", RL(24, 1) },
    { "0000000011100", RL(25, 1) }, { "0000000011011", RL(26, 1) }, { "00000000011111", RL(0, 16) }, { "00000000011110", RL(0, 17) },
    { "00000000011101", RL(0, 18) }, { "00000000011100", RL(0, 19) }, { "00000000011011", RL(0, 20) }, { "00000000011010", RL(0, 21) },
    { "00000000011001", RL(0, 22) }, { "00000000011000", RL(0, 23) }, { "00000000010111", RL(0, 24) }, { "00000000010110", RL(0, 25) },
    { "00000000010101", RL(0, 26) }, { "00000000010100", RL(0, 27) }, { "00000000010011", RL(0, 28) }, { "00000000010010", RL(0, 29) },
    { "00000000010001", RL(0, 30) }, { "00000000010000", RL(0, 31) }, { "000000000011000", RL(0, 32) }, { "000000000010111", RL(0, 33) },
    { "000000000010110", RL(0, 34) }, { "000000000010101", RL(0, 35) }, { "000000000010100", RL(0, 36) }, { "000000000010011", RL(0, 37) },
    { "000000000010010", RL(0, 38) }, { "000000000010001", RL(0, 39) }, { "000000000010000", RL(0, 40) }, { "000000000011111", RL(1, 8) },
    { "000000000011110", RL(1, 9) }, { "000000000011101", RL(1, 10) }, { "000000000011100", RL(1, 11) }, { "000000000011011", RL(1, 12) },
    { "000000000011010", RL(1, 13) }, { "000000000011001", RL(1, 14) }, { "0000000000010011", RL(1, 15) }, { "0000000000010010", RL(1, 16) },
    { "0000000000010001", RL(1, 17) }, { "0000000000010000", RL(1, 18) }, { "0000000000010100", RL(6, 3) }, { "0000000000011010", RL(11, 2) },
    { "0000000000011001", RL(12, 2) }, { "0000000000011000", RL(13, 2) }, { "0000000000010111", RL(14, 2) }, { "0000000000010110", RL(15, 2) },
    { "0000000000010101", RL(16, 2) }, { "0000000000011111", RL(27, 1) }, { "0000000000011110", RL(28, 1) }, { "0000000000011101", RL(29, 1) },
    { "0000000000011100", RL(30, 1) }, { "0000000000011011", RL(31, 1) }, { 0, 0 },
};

static void build(Table *t, u32 width, const Code *codes)
{
    if (!t->entries) {
        t->width = width;
        t->entries = calloc((size_t)1 << width, sizeof(*t->entries));
        if (!t->entries) {
            ffxFatal("out of memory");
        }
    }
    for (; codes->bits; codes++) {
        u32 length = (u32)strlen(codes->bits), first = 0, i;

        for (i = 0; i < length; i++) {
            first = first << 1 | (codes->bits[i] == '1');
        }
        first <<= width - length;
        for (i = 0; i < 1u << (width - length); i++) {
            if (t->entries[first + i].length) {
                ffxFatal("IPU: the code %s is not unique", codes->bits);
            }
            t->entries[first + i].value = codes->value;
            t->entries[first + i].length = (u8)length;
        }
    }
}

static int decode(const Table *t)      /* NOTHING if there is no such code */
{
    u32 bits = peek(t->width);

    if (!t->entries[bits].length) {
        return NOTHING;
    }
    skip(t->entries[bits].length);
    return t->entries[bits].value;
}

/* ---- blocks ---- */

static const u8 c_Zigzag[64] = {
    0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63,
};
static const u8 c_Alternate[64] = {
    0, 8, 16, 24, 1, 9, 2, 10, 17, 25, 32, 40, 48, 56, 57, 49, 41, 33, 26, 18, 3, 11, 4, 12, 19, 27, 34, 42, 50, 58, 35, 43,
    51, 59, 20, 28, 5, 13, 6, 14, 21, 29, 36, 44, 52, 60, 37, 45, 53, 61, 22, 30, 7, 15, 23, 31, 38, 46, 54, 62, 39, 47, 55, 63,
};
static const u8 c_Scale[32] = {        /* 7.4.2.2, q_scale_type 1 */
    0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 14, 16, 18, 20, 22, 24, 28, 32, 36, 40, 44, 48, 52, 56, 64, 72, 80, 88, 96, 104, 112,
};
/* MPEG-2 default intra matrix, table 6-4. Memory movies can start before
 * the first SETIQ. An IPU reset leaves uploaded matrices in place. */
static u8 s_Matrix[2][64] = { {
     8, 16, 19, 22, 26, 27, 29, 34, 16, 16, 22, 24, 27, 29, 34, 37,
    19, 22, 26, 27, 29, 34, 34, 38, 22, 22, 26, 27, 29, 34, 37, 40,
    22, 26, 27, 29, 32, 35, 40, 48, 26, 27, 29, 32, 35, 40, 48, 58,
    26, 27, 29, 34, 38, 46, 56, 69, 27, 29, 35, 38, 46, 56, 69, 83,
} };
static int s_Dc[3];
static float s_Cosine[8][8];           /* frequency, place */

static int clampTo(int x, int low, int high)
{
    return x < low ? low : x > high ? high : x;
}

static void inverseDct(const int *in, s16 *out, int stride)
{
    float rows[8][8];
    int x, y, u;

    for (y = 0; y < 8; y++) {
        for (x = 0; x < 8; x++) {
            rows[y][x] = 0;
        }
        for (u = 0; u < 8; u++) {
            float c = (float)in[y * 8 + u];

            for (x = 0; c != 0 && x < 8; x++) {
                rows[y][x] += c * s_Cosine[u][x];
            }
        }
    }
    for (y = 0; y < 8; y++) {
        float sum[8] = { 0 };

        for (u = 0; u < 8; u++) {
            for (x = 0; x < 8; x++) {
                sum[x] += rows[u][x] * s_Cosine[u][y];
            }
        }
        for (x = 0; x < 8; x++) {
            out[y * stride + x] = (s16)clampTo((int)floorf(sum[x] + 0.5f), -256, 255);
        }
    }
}

/* 7.2 to 7.4; returns 0 if a code is wrong */
static int readBlock(int component, int intra, u32 control, int scale, int *f)
{
    const u8 *scan = control >> 20 & 1 ? c_Alternate : c_Zigzag, *matrix = s_Matrix[!intra];
    const Table *table = intra && (control >> 21 & 1) ? &s_One : &s_Zero;
    int precision = (int)(control >> 16 & 3), n = 0, sum = 0, i, first = !intra;

    memset(f, 0, 64 * sizeof(*f));
    if (intra) {
        int size = decode(component ? &s_ChromaSize : &s_LumaSize), difference = 0;

        if (size == NOTHING) {
            return 0;
        }
        if (size) {
            difference = (int)take((u32)size);
            if (!(difference >> (size - 1))) {
                difference -= (1 << size) - 1;
            }
        }
        s_Dc[component] += difference;
        f[0] = s_Dc[component] * (8 >> precision);
        n = 1;
    }
    for (;;) {
        int code, run, level, at;

        if (first && peek(1)) {      /* here "1" cannot mean the end of the block */
            skip(1);
            code = RL(0, 1);
        } else {
            code = decode(table);
        }
        first = 0;
        if (code == END_OF_BLOCK) {
            break;
        }
        if (code == NOTHING) {
            return 0;
        }
        if (code == ESCAPE) {
            run = (int)take(6);
            if (control >> 23 & 1) {      /* MPEG-1 */
                level = (int)take(8);
                level = level == 0 ? (int)take(8) : level == 128 ? (int)take(8) - 256 : level > 128 ? level - 256 : level;
            } else {
                level = (int)take(12);
                level -= level & 0x800 ? 0x1000 : 0;
            }
        } else {
            run = code >> 8;
            level = code & 255;
            level = take(1) ? -level : level;
        }
        n += run;
        if (n > 63) {
            return 0;
        }
        at = scan[n++];
        level = (2 * level + (intra ? 0 : (level > 0) - (level < 0))) * matrix[at] * scale / 32;
        f[at] = level;
    }
    for (i = 0; i < 64; i++) {
        f[i] = clampTo(f[i], -2048, 2047);
        sum += f[i];
    }
    if (!(sum & 1)) {
        f[63] ^= 1;
    }
    return 1;
}

/* A macroblock: 16x16 values of Y, 8x8 of Cb and of Cr, 16 bits each */
static int decodeBlocks(u32 command, u32 *control, s16 *out)
{
    int intra = command >> 27 & 1, i, f[64], good = 1, field = command >> 25 & 1;
    u32 code = command >> 16 & 31, pattern = 63;
    int scale = *control >> 22 & 1 ? c_Scale[code] : (int)code * 2;

    if (command >> 26 & 1) {
        s_Dc[0] = s_Dc[1] = s_Dc[2] = 1 << (7 + (*control >> 16 & 3));
    }
    memset(out, 0, 384 * sizeof(*out));
    if (!intra) {
        int p = decode(&s_Pattern);

        good = p != NOTHING;
        pattern = good ? (u32)p : 0;
    }
    *control = (*control & ~0x3F00u) | pattern << 8;
    for (i = 0; i < 6 && good; i++) {
        if (pattern & 32 >> i) {
            good = readBlock(i < 4 ? 0 : i - 3, intra, *control, scale, f);
            if (good && i < 4) {
                int row = i >> 1;

                inverseDct(f, out + (field ? row * 16 : row * 128) + (i & 1) * 8, field ? 32 : 16);
            } else if (good) {
                inverseDct(f, out + 256 + (i - 4) * 64, 8);
            }
        }
    }
    if (!good) {
        FFX_STUB("IPU bit stream", "a wrong code in a macroblock");
        *control |= ERROR_CODE;
    }
    if (peek(23) == 0) {      /* what a slice ends with; also at the end of the data */
        *control |= START_CODE;
    }
    return good;
}

/* ---- colours ---- */

static u32 s_Threshold[2];

static void sendColors(const u8 *in, u32 command)
{
    static const s8 dither[4][4] = { { -4, 0, -3, 1 }, { 2, -2, 3, -1 }, { -3, 1, -4, 0 }, { 3, -1, 2, -2 } };
    u32 small = command >> 27 & 1, dithered = command >> 26 & 1;
    u32 wide[256];
    u16 narrow[256];
    int x, y;

    for (y = 0; y < 16; y++) {
        for (x = 0; x < 16; x++) {
            int c = (y / 2) * 8 + x / 2, l = 149 * (in[y * 16 + x] - 16) + 64, cb = in[256 + c] - 128, cr = in[320 + c] - 128;
            int r = clampTo((l + 204 * cr) >> 7, 0, 255), g = clampTo((l - 50 * cb - 104 * cr) >> 7, 0, 255);
            int b = clampTo((l + 258 * cb) >> 7, 0, 255);
            u32 most = (u32)(r > g ? r : g), a;

            most = (u32)b > most ? (u32)b : most;
            a = most < s_Threshold[0] ? 0 : most < s_Threshold[1] ? 0x40 : 0x80;
            if (small) {
                int d = dithered ? dither[y & 3][x & 3] : 0;

                narrow[y * 16 + x] = (u16)(clampTo(r + d, 0, 255) >> 3 | clampTo(g + d, 0, 255) >> 3 << 5 |
                                           clampTo(b + d, 0, 255) >> 3 << 10 | (a == 0x40 ? 0x8000 : 0));
            } else {
                wide[y * 16 + x] = (u32)r | (u32)g << 8 | (u32)b << 16 | a << 24;
            }
        }
    }
    send(small ? (const void *)narrow : wide, small ? sizeof(narrow) : sizeof(wide));
}

static void convertColors(u32 command)
{
    u32 blocks = command & 0x7FF, i;

    skip((8 - s_At) & 7);
    for (i = 0; i < blocks; i++) {
        if (left() < 384 * 8) {
            FFX_STUB("IPU CSC", "not enough data for the picture");
            return;
        }
        sendColors(s_Input + s_At / 8, command);
        skip(384 * 8);
    }
}

/* Memory movies contain intra pictures. The command supplies the first
 * quantiser. Subsequent macroblocks have an address increment of one. */
static void decodeIntra(u32 command, u32 *control)
{
    s16 samples[384];
    u8 pixels[384];
    u32 quant = command & 0x1F0000, first = 1, i;

    skip(command & 63);
    while (peek(23)) {
        u32 block = 1u << 27;

        if (!first && decode(&s_Increment) != 1)
            break;
        if (!take(1)) {
            if (!take(1))
                break;
            quant = take(5) << 16;
        }
        if (command & (1u << 24))
            block |= take(1) << 25;
        if (!decodeBlocks(block | first << 26 | quant, control, samples))
            return;
        for (i = 0; i < 384; i++)
            pixels[i] = (u8)clampTo(samples[i], 0, 255);
        sendColors(pixels, command);
        first = 0;
    }
    if (peek(23) || first) {
        *control |= ERROR_CODE;
        FFX_STUB("IPU IDEC", "invalid intra macroblock header");
    } else {
        skip((8 - s_At) & 7);
        *control |= START_CODE;
    }
}

/* ---- commands ---- */

void ipuReset(void)
{
    int u, x;

    if (!s_Zero.entries) {
        build(&s_Increment, 11, c_Increment);
        build(&s_Pattern, 9, c_Pattern);
        build(&s_Motion, 10, c_Motion);
        build(&s_LumaSize, 9, c_LumaSize);
        build(&s_ChromaSize, 10, c_ChromaSize);
        build(&s_Zero, 16, c_Zero);
        build(&s_Zero, 16, c_Both);
        build(&s_One, 16, c_One);
        build(&s_One, 16, c_Both);
        for (u = 0; u < 8; u++) {
            for (x = 0; x < 8; x++) {
                s_Cosine[u][x] = (float)(cos((2 * x + 1) * u * 3.14159265358979323846 / 16) * (u ? 0.5 : 0.35355339059327376220));
            }
        }
    }
    s_InputSize = s_At = s_OutputSize = s_ToBytes = 0;
}

/* The lower half of a result is the value, the upper half the length of the code */
static u32 decodeSymbol(u32 command, u32 *control)
{
    enum { END = 4 };
    u32 before = s_At, table = command >> 26 & 3;
    int value = NOTHING;

    if (!left()) {
        FFX_STUB("IPU input", "a picture ends too early");
        *control |= ERROR_CODE | START_CODE;
        return END;
    }
    if (table == 0) {
        value = decode(&s_Increment);
    } else if (table == 2) {
        value = decode(&s_Motion);
        if (value > 0 && take(1)) {
            value = -value;
        }
    } else if (table == 3) {
        value = !take(1) ? 0 : take(1) ? -1 : 1;
        return ((u32)value & 0xFFFF) | (s_At - before) << 16;
    } else {
        FFX_STUB("IPU VDEC of a macroblock type", "no result");
    }
    if (value == NOTHING && s_At == before) {
        *control |= ERROR_CODE;
        return 0;
    }
    return ((u32)value & 0xFFFF) | (s_At - before) << 16;
}

u32 ipuCommand(u32 command, u32 *control)
{
    u32 i;

    *control &= ~(u32)(ERROR_CODE | START_CODE);
    switch (command >> 28) {
    case BCLR:
        s_InputSize = s_OutputSize = s_ToBytes = 0;
        s_At = 0;
        return 0;
    case BDEC: {
        s16 samples[384];

        skip(command & 63);
        decodeBlocks(command, control, samples);
        send(samples, sizeof(samples));
        return 0;
    }
    case VDEC:
        skip(command & 63);
        return decodeSymbol(command, control);
    case FDEC:
        skip(command & 63);
        return peek(16) << 16 | (skip(16), i = peek(16), s_At -= 16, i);
    case SETIQ:
        skip(command & 63);
        for (i = 0; i < 64; i++) {
            s_Matrix[command >> 27 & 1][c_Zigzag[i]] = (u8)take(8);
        }
        return 0;
    case CSC:
        convertColors(command);
        return 0;
    case SETTH:
        s_Threshold[0] = command & 0x1FF;
        s_Threshold[1] = command >> 16 & 0x1FF;
        return 0;
    case IDEC:
        decodeIntra(command, control);
        return 0;
    default:
        FFX_STUB("IPU SETVQ, PACK", "ignored");
        return 0;
    }
}
