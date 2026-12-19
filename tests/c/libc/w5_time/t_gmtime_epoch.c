// FEATURES: libc.time.gmtime libc.time.struct_tm
// MODE: run
// EXIT: 0
#include <stdio.h>
#include <time.h>

/* 1970-01-01T00:00:00Z was a Thursday, day 0 of the year. */
int main(void) {
  time_t t = 0;
  struct tm *tm = gmtime(&t);
  if (tm == 0) { printf("null\n"); return 1; }
  printf("%d %d %d %d %d %d\n", tm->tm_year, tm->tm_mon, tm->tm_mday,
         tm->tm_hour, tm->tm_min, tm->tm_sec);
  printf("%d %d %d\n", tm->tm_wday, tm->tm_yday, tm->tm_isdst);
  return 0;
}
