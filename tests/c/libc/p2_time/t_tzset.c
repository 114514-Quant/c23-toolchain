#define _DEFAULT_SOURCE 1
// FEATURES: libc.time_posix.tzset libc.time_posix.gmtime_r
#include <stdio.h>
#include <time.h>

/* tzset() is a no-op on the single UTC time scale; afterwards the calendar
 * conversions still work.  1000000000 is 2001-09-09 01:46:40 UTC. */
int main(void) {
  time_t t = 1000000000;
  struct tm tm;
  tzset();
  if (gmtime_r(&t, &tm) != &tm) return 1;
  if (tm.tm_year != 101 || tm.tm_mon != 8 || tm.tm_mday != 9) return 2;
  if (tm.tm_hour != 1 || tm.tm_min != 46 || tm.tm_sec != 40) return 3;
  printf("ok\n");
  return 0;
}
