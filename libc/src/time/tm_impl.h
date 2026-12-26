/* tm_impl.h — internal helpers of the <time.h> implementation (not installed,
 * not part of the public interface). lean-c23 W2-LIBC-TIME.
 *
 * The library has a single UTC time scale (docs/DESIGN.md §2), so localtime is
 * gmtime and mktime is timegm. The calendar arithmetic is the standard
 * proleptic-Gregorian pair of algorithms (days <-> y/m/d), valid over the
 * whole range of a 64-bit day count; every conversion goes through them, so
 * out-of-range struct tm fields normalize exactly as C23 §7.27.2.3 requires.
 */
#ifndef _C23_TM_IMPL_H
#define _C23_TM_IMPL_H

#include <time.h>

/* Day and month names of the "C" locale (C23 §7.27.5.1). */
extern const char __c23_wday_abbr[7][4];
extern const char __c23_wday_full[7][10];
extern const char __c23_mon_abbr[12][4];
extern const char __c23_mon_full[12][10];

/* Days since 1970-01-01 of the proleptic Gregorian date y-m-d
 * (m in [1, 12], d in [1, 31]). */
long long __c23_days_from_civil(long long y, int m, int d);

/* Inverse of __c23_days_from_civil. */
void __c23_civil_from_days(long long z, long long *y, int *m, int *d);

/* Fill all nine fields of *tm from a UTC second count (tm_isdst = 0).
 * Returns 0, or -1 if the year does not fit in int. */
int __c23_tm_from_secs(time_t t, struct tm *tm);

/* Encode *tm into a UTC second count, normalizing out-of-range fields.
 * Does not modify *tm. Returns 0, or -1 if the result does not fit in
 * time_t. */
int __c23_secs_from_tm(const struct tm *tm, time_t *out);

#endif /* !_C23_TM_IMPL_H */
