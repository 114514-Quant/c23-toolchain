/* time.c — time(), clock(), difftime() and the timespec_get() family.
 * lean-c23 W2-LIBC-TIME.
 *
 * time() and timespec_get(TIME_UTC) read CLOCK_REALTIME; clock() reads the
 * process CPU-time clock and scales it to CLOCKS_PER_SEC units. The kernel
 * clock ids match the C23 TIME_* bases one to one. Raw syscalls come from the
 * locked contract libc/src/internal/syscall.h; __syscall_ret turns a -errno
 * result into -1 plus errno.
 */
#include <time.h>
#include "../internal/syscall.h"

/* Linux x86-64 clock ids (kernel ABI, not in any installed header). */
#define _C23_CLOCK_REALTIME 0
#define _C23_CLOCK_MONOTONIC 1
#define _C23_CLOCK_PROCESS_CPUTIME_ID 2
#define _C23_CLOCK_THREAD_CPUTIME_ID 3

static int clock_id(int base)
{
	switch (base) {
	case TIME_UTC:            return _C23_CLOCK_REALTIME;
	case TIME_MONOTONIC:      return _C23_CLOCK_MONOTONIC;
	case TIME_ACTIVE:         return _C23_CLOCK_PROCESS_CPUTIME_ID;
	case TIME_THREAD_ACTIVE:  return _C23_CLOCK_THREAD_CPUTIME_ID;
	default:                  return -1;
	}
}

time_t time(time_t *timer)
{
	struct timespec ts;

	if (__syscall_ret(__syscall2(SYS_clock_gettime, _C23_CLOCK_REALTIME,
	                             (long)&ts)) < 0)
		return (time_t)-1;
	if (timer != 0)
		*timer = ts.tv_sec;
	return ts.tv_sec;
}

clock_t clock(void)
{
	struct timespec ts;

	if (__syscall_ret(__syscall2(SYS_clock_gettime,
	                             _C23_CLOCK_PROCESS_CPUTIME_ID,
	                             (long)&ts)) < 0)
		return (clock_t)-1;
	/* nanoseconds -> CLOCKS_PER_SEC units; a 64-bit second count scaled by
	 * 1e6 cannot overflow before ~292000 years of CPU time */
	return (clock_t)(ts.tv_sec * CLOCKS_PER_SEC
	                 + ts.tv_nsec / (1000000000L / CLOCKS_PER_SEC));
}

double difftime(time_t t1, time_t t0)
{
	/* The unsigned subtraction wraps modulo 2^64, which is exactly the
	 * mathematical difference whenever that difference is representable
	 * in time_t. */
	return (double)(long long)((unsigned long long)t1 - (unsigned long long)t0);
}

int timespec_get(struct timespec *ts, int base)
{
	int clk = clock_id(base);

	if (clk < 0)
		return 0;
	if (__syscall_ret(__syscall2(SYS_clock_gettime, clk, (long)ts)) < 0)
		return 0;
	return base;
}

int timespec_getres(struct timespec *ts, int base)
{
	int clk = clock_id(base);

	if (clk < 0)
		return 0;
	if (__syscall_ret(__syscall2(SYS_clock_getres, clk, (long)ts)) < 0)
		return 0;
	return base;
}
