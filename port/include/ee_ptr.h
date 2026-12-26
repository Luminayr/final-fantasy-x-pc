#ifndef EE_PTR_H
#define EE_PTR_H

#include "ee_data.h"

/* A pointer that is a word with the PS2 address, as on the PS2: every pointer in the memory of an effect overlay, and those in
 * structures of the game that overlays share (EE_PTR). See docs/OVERLAYS.md.
 *   EE_PTR(type) name;         member of a structure: a pointer to `type`
 *   EE_GET(type, word)         the pointer, of the given type
 *   EE_PUT(pointer)            the word for a pointer, a function or an array
 *   EE_STEP(type, word, + 1)   word += 1 and its new value; EE_STEP_AFTER: its old one
 *   EE_ARGUMENT(name)          at the start of a function: tables of callbacks give a pointer as an int, and the caller cannot know
 *   EE_WIDE(word)              the pointer as uptr, for functions of the game that take an address as a number
 *   EE_NUMBER(pointer)         the word in a pointer's place, for functions of the game that take a number which a file declares as a
 *                              pointer: the key of an effect looks like an address when a fighter has cast 16 times */
typedef unsigned int EePtr;

/* The function of the overlay in memory that begins at 0x01B00000 + 4 * index, as its place in the table, or 0 */
#define FFX_OVERLAY_START 0x01B00000u
#define FFX_OVERLAY_SPACE 0x400000u
extern unsigned short ffxOverlayFunctionAt[];
void *ffxOverlayPointer(EePtr word);
EePtr ffxOverlayWord(const void *pointer);

static __inline__ void *ffxGetPointer(EePtr word)
{
    /* the heaps and the overlay itself; variables of the game, below, can have a place of their own */
    if (word - 0x00800000u < FFX_IMAGE_SIZE - 0x00800000u &&
        (word - FFX_OVERLAY_START >= FFX_OVERLAY_SPACE || !ffxOverlayFunctionAt[(word - FFX_OVERLAY_START) >> 2])) {
        return ffxImage + word;
    }
    return ffxOverlayPointer(word);
}

static __inline__ EePtr ffxPutPointer(const void *pointer)
{
    __UINTPTR_TYPE__ at = (__UINTPTR_TYPE__)pointer - (__UINTPTR_TYPE__)ffxImage;

    return at < FFX_IMAGE_SIZE ? (EePtr)at : ffxOverlayWord(pointer);
}

#define EE_GET(type, word) ((type)ffxGetPointer((EePtr)(word)))
#define EE_PUT(pointer) ffxPutPointer((const void *)(pointer))
#define EE_STEP(type, word, change) \
    __extension__({ EePtr *word_ = &(word); type value_ = EE_GET(type, *word_) change; *word_ = EE_PUT(value_); value_; })
#define EE_STEP_AFTER(type, word, change) \
    __extension__({ EePtr *word_ = &(word); type value_ = EE_GET(type, *word_); *word_ = EE_PUT(value_ change); value_; })
#ifdef _WIN32
void *ffxArgumentPointer(EePtr word);
#else
#define ffxArgumentPointer ffxGetPointer
#endif
#define EE_ARGUMENT(name) \
    do { if ((__UINTPTR_TYPE__)(name) >> 32 == 0 && (name) != 0) (name) = (__typeof__(name))ffxArgumentPointer((EePtr)(__UINTPTR_TYPE__)(name)); } while (0)
#define EE_WIDE(word) ((__UINTPTR_TYPE__)ffxGetPointer((EePtr)(word)))
#define EE_NUMBER(pointer) ((void *)(__UINTPTR_TYPE__)EE_PUT(pointer))

/* EE_PTR(type) is a pointer to `type`; EE_FN(type) has a type that is a pointer already, for a function. For the tools that parse
 * the sources (FFX_PARSE) they are pointers with a mark. */
#ifdef FFX_PARSE
#define EE_PTR(type) __typeof__(type) * __attribute__((annotate("ee")))
#define EE_FN(type) __attribute__((annotate("ee"))) type
#else
#define EE_PTR(type) EePtr
#define EE_FN(type) EePtr
#endif

#endif
