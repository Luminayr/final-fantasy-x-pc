/* Zero-filled storage in which many symbols have fixed places:
 *   STORAGE_BEGIN(base)   at base, "symbol", offset ...   STORAGE_END(size)
 * This file is assembler and not C, because compilers for macOS allow the linker to move each variable of a C file. */
#if defined(__APPLE__)
#define STORAGE_BEGIN(base) .section __DATA,__ffx_data,zerofill %% .balign 16384 %% .globl _##base %% _##base:
.macro at base, name, offset
.globl "_\name"
.set "_\name", _\base + \offset
.endm
#else
#if defined(_WIN32)
#define STORAGE_BEGIN(base) .section .bss, "bw" ; .balign 4096 ; .globl base ; base:
#else
.section .note.GNU-stack, "", %progbits
#define STORAGE_BEGIN(base) .section .bss.base, "aw", %nobits ; .balign 65536 ; .globl base ; base:
#endif
.macro at base, name, offset
.globl "\name"
.set "\name", \base + \offset
.endm
#endif
#define STORAGE_END(size) .space size
