#ifndef PORT_SYMBOL_H
#define PORT_SYMBOL_H

/* The name of a C symbol as the linker sees it, for `extern f() __asm__(PORT_SYMBOL("other_name"))`. */
#define PORT_STR2(x) #x
#define PORT_STR(x) PORT_STR2(x)
#define PORT_SYMBOL(name) PORT_STR(__USER_LABEL_PREFIX__) name

#include "ee_data.h"

#endif
