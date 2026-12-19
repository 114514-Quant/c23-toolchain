/* bits/annexk_handler.h -- runtime-constraint handlers (C23 K.3.6.1), declared by <stdlib.h> when
   __STDC_WANT_LIB_EXT1__ == 1.  The implementation-defined default handler is abort_handler_s.
   Implementation: libc/src/annexk/constraint.c. */
#ifndef __C23_ANNEXK_HANDLER_H
#define __C23_ANNEXK_HANDLER_H
#include <bits/annexk_errno_t.h>
typedef void (*constraint_handler_t)(const char *restrict msg, void *restrict ptr, errno_t error);
constraint_handler_t set_constraint_handler_s(constraint_handler_t handler);
void abort_handler_s(const char *restrict msg, void *restrict ptr, errno_t error);
void ignore_handler_s(const char *restrict msg, void *restrict ptr, errno_t error);
#endif
