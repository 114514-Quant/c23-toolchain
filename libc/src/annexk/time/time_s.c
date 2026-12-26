/* time_s.c -- C23 Annex K time conversion functions (K.3.8.2.1-K.3.8.2.4):
 * asctime_s, ctime_s, gmtime_s, localtime_s.
 *
 * gmtime_s/localtime_s take the timer first and the result second, in the
 * order of the C standard (not the MSVC order).  The library has a single
 * UTC time scale, so localtime is gmtime (docs/DESIGN.md §2).
 */
#include "../../internal/annexk.h" /* __c23_constraint_violation (include first) */
#include <stdint.h>               /* RSIZE_MAX (bits/annexk_rsize_max.h) */
#include <time.h>

#include "../../time/tm_impl.h"

/* Is the broken-down time normalized and the calendar year in [0, 9999]? */
static int tm_valid(const struct tm *timeptr) {
  long long year = (long long)timeptr->tm_year + 1900;

  if (timeptr->tm_sec < 0 || timeptr->tm_sec > 60)
    return 0;
  if (timeptr->tm_min < 0 || timeptr->tm_min > 59)
    return 0;
  if (timeptr->tm_hour < 0 || timeptr->tm_hour > 23)
    return 0;
  if (timeptr->tm_mday < 1 || timeptr->tm_mday > 31)
    return 0;
  if (timeptr->tm_mon < 0 || timeptr->tm_mon > 11)
    return 0;
  if (timeptr->tm_wday < 0 || timeptr->tm_wday > 6)
    return 0;
  if (timeptr->tm_yday < 0 || timeptr->tm_yday > 365)
    return 0;
  return year >= 0 && year <= 9999;
}

/* asctime_s (K.3.8.2.1) */

errno_t asctime_s(char *s, rsize_t maxsize, const struct tm *timeptr) {
  char *p;
  long long year;
  int v;

  if (s == NULL || timeptr == NULL || maxsize < 26 || maxsize > RSIZE_MAX ||
      !tm_valid(timeptr)) {
    if (s != NULL && maxsize != 0 && maxsize <= RSIZE_MAX)
      s[0] = '\0';
    __c23_constraint_violation("asctime_s: invalid argument", NULL, EINVAL);
    return EINVAL;
  }
  /* " Www Mmm dd hh:mm:ss yyyy\n" without the leading space: 25 characters
   * plus the terminator (C23 K.3.8.2.1) */
  s[0] = __c23_wday_abbr[timeptr->tm_wday][0];
  s[1] = __c23_wday_abbr[timeptr->tm_wday][1];
  s[2] = __c23_wday_abbr[timeptr->tm_wday][2];
  s[3] = ' ';
  s[4] = __c23_mon_abbr[timeptr->tm_mon][0];
  s[5] = __c23_mon_abbr[timeptr->tm_mon][1];
  s[6] = __c23_mon_abbr[timeptr->tm_mon][2];
  s[7] = ' ';
  p = s + 8;
  v = timeptr->tm_mday; /* %2d: space-padded width 2 */
  *p++ = (char)(v < 10 ? ' ' : '0' + v / 10);
  *p++ = (char)('0' + v % 10);
  *p++ = ' ';
  v = timeptr->tm_hour; /* %.2d */
  *p++ = (char)('0' + v / 10);
  *p++ = (char)('0' + v % 10);
  *p++ = ':';
  v = timeptr->tm_min; /* %.2d */
  *p++ = (char)('0' + v / 10);
  *p++ = (char)('0' + v % 10);
  *p++ = ':';
  v = timeptr->tm_sec; /* %.2d */
  *p++ = (char)('0' + v / 10);
  *p++ = (char)('0' + v % 10);
  *p++ = ' ';
  {
    char tmp[8];
    int n = 0;
    year = (long long)timeptr->tm_year + 1900;
    while (year > 0) { /* %4d: space-padded width 4 */
      tmp[n++] = (char)('0' + (int)(year % 10));
      year /= 10;
    }
    while (n < 4)
      tmp[n++] = ' ';
    while (n > 0)
      *p++ = tmp[--n];
  }
  *p++ = '\n';
  *p = '\0';
  return 0;
}

/* ctime_s (K.3.8.2.2): equivalent to asctime_s(s, maxsize,
 * localtime_s(timer)) */

errno_t ctime_s(char *s, rsize_t maxsize, const time_t *timer) {
  struct tm tm;

  if (s == NULL || timer == NULL || maxsize < 26 || maxsize > RSIZE_MAX) {
    if (s != NULL && maxsize != 0 && maxsize <= RSIZE_MAX)
      s[0] = '\0';
    __c23_constraint_violation("ctime_s: invalid argument", NULL, EINVAL);
    return EINVAL;
  }
  if (localtime_s(timer, &tm) == NULL) {
    if (s != NULL && maxsize != 0 && maxsize <= RSIZE_MAX)
      s[0] = '\0';
    return EINVAL; /* the time cannot be converted */
  }
  return asctime_s(s, maxsize, &tm);
}

/* gmtime_s (K.3.8.2.3) / localtime_s (K.3.8.2.4): timer first, result
 * second, in the order of the C standard */

struct tm *gmtime_s(const time_t *restrict timer,
                    struct tm *restrict result) {
  if (timer == NULL || result == NULL) {
    __c23_constraint_violation("gmtime_s: null timer or result", NULL, EINVAL);
    return NULL;
  }
  return gmtime_r(timer, result);
}

struct tm *localtime_s(const time_t *restrict timer,
                       struct tm *restrict result) {
  if (timer == NULL || result == NULL) {
    __c23_constraint_violation("localtime_s: null timer or result", NULL,
                               EINVAL);
    return NULL;
  }
  return localtime_r(timer, result);
}
