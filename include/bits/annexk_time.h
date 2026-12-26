/* bits/annexk_time.h -- C23 Annex K bounds-checking interfaces of <time.h>, declared when
   __STDC_WANT_LIB_EXT1__ == 1.  Owner: task PH3-ANNEXK-IO (K2). */
#ifndef __C23_ANNEXK_TIME_H
#define __C23_ANNEXK_TIME_H
#include <time.h>                   /* time_t, struct tm */
#include <bits/annexk_errno_t.h>
#include <bits/annexk_rsize_t.h>

/* K.3.8.1 asctime_s / ctime_s: the buffer must hold at least 26 bytes. */
errno_t asctime_s(char *s, rsize_t maxsize, const struct tm *tm);
errno_t ctime_s(char *s, rsize_t maxsize, const time_t *timer);

/* K.3.8.2.1 gmtime_s / localtime_s: parameter order follows the C standard
 * (timer first, result second), not the MSVC order. */
struct tm *gmtime_s(const time_t *restrict timer, struct tm *restrict result);
struct tm *localtime_s(const time_t *restrict timer,
                       struct tm *restrict result);

#endif
