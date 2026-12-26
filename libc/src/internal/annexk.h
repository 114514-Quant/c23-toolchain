/* internal/annexk.h -- shared helper of the C23 Annex K implementation (libc/src/annexk/). */
#ifndef __C23_INTERNAL_ANNEXK_H
#define __C23_INTERNAL_ANNEXK_H
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdlib.h>
#include <errno.h>
/* Report a runtime-constraint violation: calls the current constraint handler (K.3.6.1.1) with `msg`, `ptr`
   (may be NULL) and `error`.  Every _s function calls this exactly once per violation, before returning its
   non-zero error code. */
void __c23_constraint_violation(const char *restrict msg, void *restrict ptr, errno_t error);
#endif
