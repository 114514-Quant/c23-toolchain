// FEATURES: libc.time.mktime libc.time.timegm
// MODE: run
#include <stdio.h>
#include <time.h>

/* Larger normalizations: hour 48 and minute 600 spill into the next days. */
static void show(int year, int mon, int mday, int hour, int min, int sec) {
  struct tm tm;
  time_t t;
  tm.tm_year = year; tm.tm_mon = mon; tm.tm_mday = mday;
  tm.tm_hour = hour; tm.tm_min = min; tm.tm_sec = sec;
  tm.tm_wday = -99; tm.tm_yday = -99; tm.tm_isdst = 0;
  t = timegm(&tm);
  printf("%lld %d %d %d %d %d %d %d\n", (long long)t, tm.tm_year, tm.tm_mon,
         tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec, tm.tm_wday);
  printf("%d\n", tm.tm_yday);
}

int main(void) {
  show(70, 0, 1, 48, 0, 0);    /* 48 h -> 1970-01-03 00:00 Sat */
  show(70, 0, 1, 0, 600, 0);   /* 600 min -> 1970-01-01 10:00 */
  show(70, 0, 1, 0, 0, 120);   /* 120 s -> 00:02:00 */
  return 0;
}
