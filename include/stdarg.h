/* <stdarg.h> — C23 §7.16 variable arguments.
   va_list is the System V AMD64 va_list: struct __va_list_tag[1]
   (docs/DESIGN.md §2).  va_start accepts the C23 one-argument form as well
   as the legacy two-argument form. */
#ifndef _C23_STDARG_H
#define _C23_STDARG_H

#define __STDC_VERSION_STDARG_H__ 202311L

typedef __builtin_va_list va_list;

/* C23 (7.16.1.4): va_start takes the va_list and optionally the last named parameter, which is
   ignored.  Before C23 it takes exactly two arguments, and __VA_OPT__ does not exist there: the
   C11/C17 dialects (also with -pedantic-errors) get the classic two-argument form (ELEC-500 MAN120). */
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202311L
#define va_start(ap, ...) __builtin_va_start(ap __VA_OPT__(,) __VA_ARGS__)
#else
#define va_start(ap, last) __builtin_va_start(ap, last)
#endif
#define va_arg(ap, t) __builtin_va_arg(ap, t)
#define va_end(ap) __builtin_va_end(ap)
#define va_copy(d, s) __builtin_va_copy(d, s)

#endif /* _C23_STDARG_H */
