#ifndef EE_TABLES_H
#define EE_TABLES_H

#include "common.h"

/* Layout of the converted objects on the EE and on the host, see docs/DATA.md. All hosts have the same layout. */
enum { FFX_BYTES, FFX_ADDRESS };      /* the first two types: a byte to copy, and a word that holds an address */

typedef struct FfxField {
    u32 ee, host;   /* offsets */
    u32 count;
    u32 type;
} FfxField;

typedef struct FfxType {
    u32 ee, host;   /* sizes */
    u32 field, fields;
} FfxType;

typedef struct FfxObject {
    u32 ee;         /* address */
    u32 host;       /* offset in ffxObjects */
    u32 count;
    u32 type;
} FfxObject;

typedef struct FfxFunction {
    u32 ee;
    void (*host)(void);
} FfxFunction;

extern const FfxField ffxFields[];
extern const FfxType ffxTypes[];
extern const FfxObject ffxObjectTable[];    /* by address */
extern const u32 ffxObjectCount, ffxObjectBytes;
extern const FfxFunction ffxFunctions[];    /* by address */
extern const u32 ffxFunctionCount;
extern u8 ffxObjects[];

/* The functions that addresses can name: at first those of ffxFunctions. Of two entries for the same function or address the
 * first one counts. The table that is added must stay where it is. */
void ffxResetFunctions(void);
void ffxAddFunctions(const FfxFunction *functions, u32 count);

#endif
