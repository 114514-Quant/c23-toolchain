// FEATURES: libc.time.gmtime
// MODE: run
#include <stdio.h>
#include <time.h>

/* 2038-01-19 03:14:07 UTC (INT_MAX seconds) and 03:14:08 (2^31). */
int main(void) {
  long long vs[2];
  int i;
  vs[0] = 2147483647; vs[1] = 2147483648LL;
  for (i = 0; i < 2; i++) {
    time_t t = (time_t)vs[i];
    struct tm *tm = gmtime(&t);
    if (tm == 0) return 1;
    printf("%d %d %d %d %d %d %d %d\n", tm->tm_year, tm->tm_mon, tm->tm_mday,
           tm->tm_hour, tm->tm_min, tm->tm_sec, tm->tm_wday, tm->tm_yday);
  }
  return 0;
}
