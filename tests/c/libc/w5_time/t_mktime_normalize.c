// FEATURES: libc.time.mktime
// MODE: run
#include <stdio.h>
#include <time.h>

/* C23 7.27.2.3: out-of-range fields are normalized and written back. */
static void show(int year, int mon, int mday, int hour, int min, int sec) {
  struct tm tm;
  time_t t;
  tm.tm_year = year; tm.tm_mon = mon; tm.tm_mday = mday;
  tm.tm_hour = hour; tm.tm_min = min; tm.tm_sec = sec;
  tm.tm_wday = -99; tm.tm_yday = -99; tm.tm_isdst = 0;
  t = mktime(&tm);
  printf("%lld %d %d %d %d %d %d %d\n", (long long)t, tm.tm_year, tm.tm_mon,
         tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec, tm.tm_wday);
  printf("%d\n", tm.tm_yday);
}

int main(void) {
  show(70, 0, 1, 0, 0, 61);    /* 61 s -> 00:01:01 */
  show(70, 0, 0, 0, 0, 0);     /* mday 0 -> last day of 1969 */
  show(70, 0, 1, -1, 0, 0);    /* hour -1 -> 1969-12-31 23:00 */
  show(70, 12, 1, 0, 0, 0);    /* mon 12 -> 1971-01-01 */
  show(70, -1, 1, 0, 0, 0);    /* mon -1 -> 1969-12-01 */
  show(70, 0, 32, 0, 0, 0);    /* mday 32 -> 1970-02-01 */
  show(70, 0, 1, 25, 70, 0);   /* 25h70m -> 1970-01-02 02:10 */
  return 0;
}
