// FEATURES: libc.time.strftime
// MODE: run
#include <stdio.h>
#include <time.h>

/* ISO 8601 week date: %G (year), %g (2-digit), %V (week).
 * Edges: 2021-01-01 belongs to 2020-W53; 2021-01-04 starts 2021-W01;
 * 2019-12-30 starts 2020-W01; 2020-12-31 is 2020-W53. */
static void show(long long tt) {
  time_t t = (time_t)tt;
  struct tm m, *tm = gmtime_r(&t, &m);
  char b[64];
  if (tm == 0) { printf("null\n"); return; }
  fputs(strftime(b, sizeof b, "%G-W%V|%g", tm) ? b : "ERR", stdout); fputs("\n", stdout);
}

int main(void) {
  show(1609459200);   /* 2021-01-01 Fri */
  show(1609718400);   /* 2021-01-04 Mon */
  show(1577664000);   /* 2019-12-30 Mon */
  show(1609372800);   /* 2020-12-31 Thu */
  show(0);            /* 1970-01-01 Thu */
  return 0;
}
