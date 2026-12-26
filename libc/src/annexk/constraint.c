/* constraint.c -- C23 Annex K runtime-constraint handlers (K.3.6.1).
 *
 * set_constraint_handler_s installs a handler and returns the previously registered one; a null argument
 * restores the implementation-defined default, which is abort_handler_s.  The registered handler is shared by
 * all threads (the standard has no per-thread handler); it is read and written atomically.
 */
#include "../internal/annexk.h"
#include <stdio.h>

static constraint_handler_t current_handler;   /* NULL = default (abort_handler_s) */

static constraint_handler_t effective(constraint_handler_t h)
{
	return h ? h : abort_handler_s;
}

constraint_handler_t set_constraint_handler_s(constraint_handler_t handler)
{
	constraint_handler_t prev = __atomic_exchange_n(&current_handler, handler, __ATOMIC_SEQ_CST);
	return effective(prev);
}

void abort_handler_s(const char *restrict msg, void *restrict ptr, errno_t error)
{
	(void)ptr;
	fprintf(stderr, "abort_handler_s: %s (errno_t %d)\n", msg ? msg : "runtime-constraint violation", error);
	abort();
}

void ignore_handler_s(const char *restrict msg, void *restrict ptr, errno_t error)
{
	(void)msg;
	(void)ptr;
	(void)error;
}

void __c23_constraint_violation(const char *restrict msg, void *restrict ptr, errno_t error)
{
	constraint_handler_t h = __atomic_load_n(&current_handler, __ATOMIC_SEQ_CST);
	effective(h)(msg, ptr, error);
}
