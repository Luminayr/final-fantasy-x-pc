#ifndef FFX_CHARACTER_NODE_INIT_H
#define FFX_CHARACTER_NODE_INIT_H

#include "common.h"

/* Argument of EgoChr_init and EgoChr_init_base: the new character node and its parent. With bit 0 of `flags`
 * characterId is the number of a character of the event script, without it a battle number. */
typedef struct {
    void *object;
    void *parent;
    s32 characterId;
    u8 flags;
} CharacterNodeInit;

#endif
