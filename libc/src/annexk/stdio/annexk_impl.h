/* annexk_impl.h -- internal contracts of the Annex K strict cores.
 * The strict variants of the shared printf/scanf engines live in
 * libc/src/printf/core.c and libc/src/scanf/scanf.c; the _s entry points in
 * libc/src/annexk/ drive them through these hooks. */
#ifndef __C23_ANNEXK_IMPL_H
#define __C23_ANNEXK_IMPL_H
#include <stdarg.h>
#include <stddef.h>

/* Strict formatted output: %n in the format or a null %s/%ls argument is a
 * runtime-constraint violation (reported exactly once through
 * __c23_constraint_violation) and stops all output; returns -1. */
int __c23_vformat_s(void (*out)(void *ctx, const char *s, size_t n),
                     void *ctx, const char *fmt, va_list ap);

/* Strict formatted input: any null receiving pointer is a runtime-constraint
 * violation; the c, s and [ conversions consume an rsize_t size argument
 * after the pointer (unless assignment-suppressed). */
int __c23_vscan_s(int (*get)(void *ctx), void (*unget)(int c, void *ctx),
                  void *ctx, const char *fmt, va_list ap);

#endif
