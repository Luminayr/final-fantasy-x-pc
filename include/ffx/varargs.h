#ifndef FFX_VARARGS_H
#define FFX_VARARGS_H

/* The compiler bundle has no stdarg.h. On the EE a va_list points at the saved argument registers: 8-byte slots just
 * below the stack arguments. VA_START_SLOTS takes the number of argument registers after the last named parameter. */
typedef __builtin_va_list va_list;
#define VA_START_SLOTS(ap, last, slots) __builtin_va_start(ap, last)
#define va_start(ap, last) __builtin_va_start(ap, last)
#define va_arg(ap, type) __builtin_va_arg(ap, type)
#define va_end(ap) __builtin_va_end(ap)

#endif
