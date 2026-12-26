#define _DEFAULT_SOURCE 1
/* clock.c — POSIX clock access: clock_gettime() and clock_getres().
 * lean-c23 PH2-POSIX-TIME.
 *
 * Thin wrappers over SYS_clock_gettime / SYS_clock_getres.  The kernel clock
 * ids are the CLOCK_* values declared in <bits/posix_time.h> (Linux x86-64
 * ABI), so no translation is needed.  __syscall_ret turns a -errno result
 * into -1 plus errno.
 */
#include <time.h>
#include <bits/posix_time.h>   /* clockid_t: not visible via <time.h> in strict ISO mode */
#include "../../internal/syscall.h"

int clock_gettime(clockid_t clk, struct timespec *tp)
{
	return __syscall_ret(__syscall2(SYS_clock_gettime, clk, (long)tp));
}

int clock_getres(clockid_t clk, struct timespec *res)
{
	return __syscall_ret(__syscall2(SYS_clock_getres, clk, (long)res));
}
