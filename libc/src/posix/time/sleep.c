#define _DEFAULT_SOURCE 1
/* sleep.c — POSIX sleeping: nanosleep() and clock_nanosleep().
 * lean-c23 PH2-POSIX-TIME.
 *
 * nanosleep is SYS_nanosleep with the C convention (-1 plus errno).
 * clock_nanosleep is SYS_clock_nanosleep and reports errors as an error
 * NUMBER (0 on success), exactly as POSIX specifies, so the raw kernel
 * result is negated instead of passed through __syscall_ret.
 */
#include <time.h>
#include <bits/posix_time.h>   /* clockid_t: not visible via <time.h> in strict ISO mode */
#include <errno.h>
#include "../../internal/syscall.h"

int nanosleep(const struct timespec *req, struct timespec *rem)
{
	return __syscall_ret(__syscall2(SYS_nanosleep, (long)req, (long)rem));
}

int clock_nanosleep(clockid_t clk, int flags, const struct timespec *req,
                    struct timespec *rem)
{
	long r = __syscall4(SYS_clock_nanosleep, clk, flags, (long)req,
	                     (long)rem);

	/* The kernel returns -errno; POSIX wants the positive error number. */
	return r < 0 ? (int)-r : (int)r;
}
