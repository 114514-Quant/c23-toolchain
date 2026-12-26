/* time.h — C23 (ISO/IEC 9899:2024) §7.27. lean-c23 Wave-1 specification.
 *
 * The library supports a single UTC time zone (no timezone database), so
 * localtime behaves like gmtime and mktime like timegm. time_t is a signed
 * 64-bit second count (LP64: long). clock() measures process CPU time in
 * CLOCKS_PER_SEC units.
 */
#ifndef _C23_TIME_H
#define _C23_TIME_H

/* size_t and NULL, defined here so the header is self-contained
 * (-nostdinc). Duplicate identical typedefs/macro definitions across
 * headers are valid C. */
#ifndef _C23_SIZE_T_DEFINED
#define _C23_SIZE_T_DEFINED
typedef unsigned long size_t;
#endif
#ifndef _C23_NULL_DEFINED
#define _C23_NULL_DEFINED
#define NULL ((void *)0)
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef long clock_t;   /* processor time; clock()/CLOCKS_PER_SEC seconds */
typedef long time_t;    /* calendar time, seconds since 1970-01-01 UTC   */

#define CLOCKS_PER_SEC 1000000L

/* Clock bases for timespec_get / timespec_getres (C23 §7.27.2.5). */
#define TIME_UTC            1
#define TIME_MONOTONIC      2
#define TIME_ACTIVE         3
#define TIME_THREAD_ACTIVE  4

struct tm {
  int tm_sec;     /* seconds after the minute  [0, 60] */
  int tm_min;     /* minutes after the hour    [0, 59] */
  int tm_hour;    /* hours since midnight      [0, 23] */
  int tm_mday;    /* day of the month          [1, 31] */
  int tm_mon;     /* months since January      [0, 11] */
  int tm_year;    /* years since 1900                  */
  int tm_wday;    /* days since Sunday         [0, 6]  */
  int tm_yday;    /* days since January 1      [0, 365]*/
  int tm_isdst;   /* daylight saving time flag (always 0 here) */
};

struct timespec {
  time_t tv_sec;   /* seconds since 1970-01-01 (or the clock's epoch) */
  long   tv_nsec;  /* nanoseconds [0, 999999999] */
};

/* Timekeeping. */
clock_t clock(void);
double difftime(time_t t1, time_t t0);
time_t mktime(struct tm *tm);          /* local time (== UTC here) */
time_t timegm(struct tm *tm);          /* UTC time (C23)           */
time_t time(time_t *timer);
int timespec_get(struct timespec *ts, int base);
int timespec_getres(struct timespec *ts, int base);

/* Conversions. */
char *asctime(const struct tm *tm);
char *asctime_r(const struct tm *tm, char *buf);
char *ctime(const time_t *timer);
char *ctime_r(const time_t *timer, char *buf);
struct tm *gmtime(const time_t *timer);
struct tm *gmtime_r(const time_t *timer, struct tm *result);
struct tm *localtime(const time_t *timer);
struct tm *localtime_r(const time_t *timer, struct tm *result);
size_t strftime(char *restrict s, size_t max, const char *restrict format,
                const struct tm *restrict tm);

#ifdef __cplusplus
}
#endif

/* Phase 2 (ELEC-500): POSIX/GNU extensions, hidden in strict ISO modes (docs/PHASE2.md). */
#include <bits/features.h>
#if __C23_POSIX_VISIBLE
#include <bits/posix_time.h>
#endif

#if defined(__STDC_WANT_LIB_EXT1__) && __STDC_WANT_LIB_EXT1__ == 1   /* C23 Annex K */
#include <bits/annexk_errno_t.h>
#include <bits/annexk_rsize_t.h>
#include <bits/annexk_time.h>
#endif

#endif /* !_C23_TIME_H */
