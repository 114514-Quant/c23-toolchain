/* <bits/posix_time.h> — POSIX/GNU extensions of <time.h> (phase 2, ELEC-500).
 * Included by <time.h> only when __C23_POSIX_VISIBLE (see <bits/features.h>); never include it
 * directly. Declares the POSIX clock and sleep facilities: the kernel clock
 * ids, clock_gettime, clock_getres, nanosleep, clock_nanosleep and tzset.
 * <sys/time.h> owns struct timeval and gettimeofday; <sys/select.h> owns
 * select/pselect.  The reentrant calendar conversions (gmtime_r, localtime_r,
 * asctime_r, ctime_r) and timegm are declared by <time.h> itself and
 * implemented in libc/src/time/tm.c.
 * OWNER: task PH2-POSIX-TIME. */
#ifndef _C23_BITS_POSIX_TIME_H
#define _C23_BITS_POSIX_TIME_H

#ifdef __cplusplus
extern "C" {
#endif

/* Clock identifiers (Linux x86-64 kernel ABI; POSIX <time.h> values).  The
 * kernel ids match the C23 timespec_get TIME_* bases one to one (see
 * libc/src/time/time.c). */
typedef int clockid_t;
#define CLOCK_REALTIME            0
#define CLOCK_MONOTONIC           1
#define CLOCK_PROCESS_CPUTIME_ID  2
#define CLOCK_THREAD_CPUTIME_ID   3

/* Flag for clock_nanosleep: the request is an absolute time on the given
 * clock instead of an interval. */
#define TIMER_ABSTIME 1

/* Clock access.  Both return 0 on success, or -1 with errno set (EINVAL for
 * an unknown clock id).  The kernel clock ids are the CLOCK_* values above,
 * so the calls are thin SYS_clock_gettime / SYS_clock_getres wrappers. */
int clock_gettime(clockid_t clk, struct timespec *tp);
int clock_getres(clockid_t clk, struct timespec *res);

/* Sleep for at least the requested interval (POSIX <time.h>).  nanosleep
 * returns 0, or -1 with errno set: EINTR when interrupted (*rem then holds
 * the remaining time), EINVAL when tv_nsec is out of [0, 999999999].
 * clock_nanosleep reports errors as an error NUMBER directly (0 on success),
 * exactly as POSIX specifies — it does not use errno. */
int nanosleep(const struct timespec *req, struct timespec *rem);
int clock_nanosleep(clockid_t clk, int flags, const struct timespec *req,
                    struct timespec *rem);

/* Time zone.  The library has a single UTC time scale (docs/DESIGN.md), so
 * tzset() has nothing to configure; it exists for source compatibility and
 * always succeeds. */
void tzset(void);

#ifdef __cplusplus
}
#endif

#endif /* !_C23_BITS_POSIX_TIME_H */
