// FEATURES: libc.time.gmtime
// MODE: run
// EXIT: 0
#include <stdio.h>
#include <time.h>

/* Negative time_t values reach back into 1969 (C23 7.27.3.2). */
int main(void) {
  long long vs[3];
  int i;
  vs[0] = -1; vs[1] = -3600; vs[2] = -86400;
  for (i = 0; i < 3; i++) {
    time_t t = (time_t)vs[i];
    struct tm *tm = gmtime(&t);
    if (tm == 0) return 1;
    printf("%d %d %d %d %d %d %d %d\n", tm->tm_year, tm->tm_mon, tm->tm_mday,
           tm->tm_hour, tm->tm_min, tm->tm_sec, tm->tm_wday, tm->tm_yday);
  }
  return 0;
}
