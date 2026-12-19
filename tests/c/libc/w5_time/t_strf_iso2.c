// FEATURES: libc.time.strftime
// MODE: run
#include <stdio.h>
#include <time.h>

/* More ISO 8601 week edges: 2016-01-03 (Sun) is 2015-W53, 2016-01-04 (Mon)
 * starts 2016-W01, 2015-12-28 (Mon) is 2015-W53, 2024-02-29 is 2024-W09. */
static void show(long long tt) {
  time_t t = (time_t)tt;
  struct tm m, *tm = gmtime_r(&t, &m);
  char b[64];
  if (tm == 0) { printf("null\n"); return; }
  fputs(strftime(b, sizeof b, "%G-W%V", tm) ? b : "ERR", stdout);
  fputs("\n", stdout);
}

int main(void) {
  show(1451779200);   /* 2016-01-03 Sun */
  show(1451865600);   /* 2016-01-04 Mon */
  show(1451260800);   /* 2015-12-28 Mon */
  show(1709164800);   /* 2024-02-29 Thu */
  return 0;
}
