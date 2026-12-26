// FEATURES: libc.time.timegm
// MODE: run
#include <stdio.h>
#include <time.h>

/* C23 7.27.2.4: timegm() encodes a struct tm as UTC. */
static time_t enc(int year, int mon, int mday, int hour, int min, int sec) {
  struct tm tm;
  tm.tm_year = year; tm.tm_mon = mon; tm.tm_mday = mday;
  tm.tm_hour = hour; tm.tm_min = min; tm.tm_sec = sec;
  tm.tm_isdst = 0;
  return timegm(&tm);
}

int main(void) {
  printf("%lld\n", (long long)enc(70, 0, 1, 0, 0, 0));
  printf("%lld\n", (long long)enc(69, 11, 31, 23, 59, 59));
  printf("%lld\n", (long long)enc(70, 0, 1, 0, 1, 1));
  printf("%lld\n", (long long)enc(100, 1, 29, 0, 0, 0));
  printf("%lld\n", (long long)enc(138, 0, 19, 3, 14, 8));
  printf("%lld\n", (long long)enc(200, 0, 1, 0, 0, 0));
  return 0;
}
