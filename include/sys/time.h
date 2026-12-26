/* <sys/time.h> — POSIX time-of-day facilities (phase 2, ELEC-500).
 * OWNER: task PH2-POSIX-TIME.
 *
 * struct timeval and gettimeofday follow the Linux x86-64 layout: 16 bytes,
 * tv_sec (time_t = long) at offset 0 and tv_usec (suseconds_t = long) at
 * offset 8, so the structure can be passed to gettimeofday(2) unchanged.
 * The timer* macros are the BSD operations glibc also provides. */
#ifndef _C23_SYS_TIME_H
#define _C23_SYS_TIME_H

#include <time.h>      /* time_t, struct timespec */

#ifndef _C23_SUSECONDS_T_DEFINED
#define _C23_SUSECONDS_T_DEFINED
typedef long suseconds_t;   /* signed microsecond count (LP64) */
#endif

struct timeval {
  time_t      tv_sec;   /* seconds since 1970-01-01 UTC */
  suseconds_t tv_usec;  /* microseconds [0, 999999] */
};

#ifdef __cplusplus
extern "C" {
#endif

/* Time of day.  tz is unused by Linux (the kernel ignores it; pass 0).
 * Returns 0, or -1 with errno set. */
int gettimeofday(struct timeval *tv, void *tz);

#ifdef __cplusplus
}
#endif

/* BSD timer operations on struct timeval (glibc <sys/time.h>).  timeradd and
 * timersub normalize the microsecond field into [0, 999999]; the inputs are
 * assumed to hold non-negative microseconds, as in glibc. */
#define timerisset(tvp)   ((tvp)->tv_sec || (tvp)->tv_usec)
#define timerclear(tvp)   ((tvp)->tv_sec = (tvp)->tv_usec = 0)
#define timercmp(a, b, op) \
  (((a)->tv_sec op (b)->tv_sec) \
   || ((a)->tv_sec == (b)->tv_sec && (a)->tv_usec op (b)->tv_usec))
#define timeradd(a, b, result) \
  do { \
    (result)->tv_sec = (a)->tv_sec + (b)->tv_sec; \
    (result)->tv_usec = (a)->tv_usec + (b)->tv_usec; \
    if ((result)->tv_usec >= 1000000) { \
      ++(result)->tv_sec; \
      (result)->tv_usec -= 1000000; \
    } \
  } while (0)
#define timersub(a, b, result) \
  do { \
    (result)->tv_sec = (a)->tv_sec - (b)->tv_sec; \
    (result)->tv_usec = (a)->tv_usec - (b)->tv_usec; \
    if ((result)->tv_usec < 0) { \
      --(result)->tv_sec; \
      (result)->tv_usec += 1000000; \
    } \
  } while (0)

#endif /* !_C23_SYS_TIME_H */
