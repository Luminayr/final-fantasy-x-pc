#ifndef EE_DATA_H
#define EE_DATA_H

/* The data of the original executable, and addresses of the PS2 on a host. See docs/DATA.md. */

/* 48 MB for addresses from 0: main memory, and the devkit memory above it that some debug code names. */
#define FFX_IMAGE_SIZE 0x3000000u
extern unsigned char ffxImage[];

/* Fill the variables from the user's own copy of the executable. Returns 0, or a message if the file is not the PAL version. */
const char *ffxLoadExecutable(const void *file, unsigned long long size);
const char *ffxLoadExecutableFile(const char *path);

/* The host address for a 32-bit PS2 address and the other way round. Hardware addresses stay as they are. */
void *ffxHostAddress(unsigned int address);
unsigned int ffxEeAddress(const void *pointer);
int ffxFindEeAddress(const void *pointer, unsigned int *address);      /* the same; 0 if the pointer has none */

/* include/ffx/disc_ptr.h leaves these to the host. */
#define DISC_PTR(type, word) ((type *)ffxHostAddress((unsigned int)(word)))
#define DISC_ADDR(pointer) ffxEeAddress((const void *)(uptr)(pointer))

#endif
