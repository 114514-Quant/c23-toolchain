// FEATURES: libc.time.strftime
// MODE: run
#include <stdio.h>
#include <time.h>

/* Week numbers: %U (Sunday first), %W (Monday first), %u, %w.
 * 2026-12-15 is a Tuesday, day-of-year 348. */
int main(void) {
  time_t t = 1797292800 + 45296;
  struct tm *tm = gmtime(&t);
  char b[64];
  if (tm == 0) return 1;
  fputs(strftime(b, sizeof b, "%U", tm) ? b : "ERR", stdout); fputs("\n", stdout);
  fputs(strftime(b, sizeof b, "%W", tm) ? b : "ERR", stdout); fputs("\n", stdout);
  fputs(strftime(b, sizeof b, "%u", tm) ? b : "ERR", stdout); fputs("\n", stdout);
  fputs(strftime(b, sizeof b, "%w", tm) ? b : "ERR", stdout); fputs("\n", stdout);
  /* 1970-01-01: Thursday, yday 0 -> both week numbers are 00 */
  {
    time_t e = 0;
    struct tm *m = gmtime(&e);
    fputs(strftime(b, sizeof b, "%U|%W|%u|%w", m) ? b : "ERR", stdout); fputs("\n", stdout);
  }
  /* 2021-01-03 is a Sunday (yday 2): %U = 01, %W = 00 */
  {
    time_t s = 1609632000;
    struct tm *m = gmtime(&s);
    fputs(strftime(b, sizeof b, "%U|%W|%u|%w", m) ? b : "ERR", stdout); fputs("\n", stdout);
  }
  return 0;
}
