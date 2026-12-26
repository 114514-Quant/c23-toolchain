// FEATURES: libc.time.localtime libc.time.localtime_r libc.time.gmtime
// MODE: run
#include <stdio.h>
#include <time.h>

/* The library has a single UTC time scale (docs/DESIGN.md 2), so
 * localtime() agrees with gmtime() field for field. */
int main(void) {
  long long vs[3];
  int i;
  vs[0] = 0; vs[1] = 1600000000; vs[2] = -1;
  for (i = 0; i < 3; i++) {
    time_t t = (time_t)vs[i];
    struct tm *l = localtime(&t);
    struct tm *g = gmtime(&t);
    if (l == 0 || g == 0) return 1;
    printf("%d %d %d %d %d %d %d %d\n", l->tm_year, l->tm_mon, l->tm_mday,
           l->tm_hour, l->tm_min, l->tm_sec, l->tm_wday, l->tm_yday);
    if (l->tm_year != g->tm_year || l->tm_mon != g->tm_mon ||
        l->tm_mday != g->tm_mday || l->tm_hour != g->tm_hour ||
        l->tm_min != g->tm_min || l->tm_sec != g->tm_sec ||
        l->tm_wday != g->tm_wday || l->tm_yday != g->tm_yday)
      return 2;
  }
  /* localtime_r fills the caller's buffer and returns it */
  {
    time_t t = 1600000000;
    struct tm b;
    struct tm *r = localtime_r(&t, &b);
    if (r != &b) return 3;
    printf("%d %d %d\n", b.tm_year, b.tm_mon, b.tm_mday);
  }
  return 0;
}
