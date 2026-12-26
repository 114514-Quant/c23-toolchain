// FEATURES: libc.time.strftime
// MODE: run
#include <stdio.h>
#include <time.h>

/* C23 7.27.5.1: numeric conversions. Base: 2026-12-15 12:34:56 UTC,
 * Tuesday, day-of-year 348. */
int main(void) {
  time_t t = 1797292800 + 45296;   /* 2026-12-15 12:34:56 */
  struct tm *tm = gmtime(&t);
  char b[64];
  if (tm == 0) return 1;
  fputs(strftime(b, sizeof b, "%Y", tm) ? b : "ERR", stdout); fputs("\n", stdout);
  fputs(strftime(b, sizeof b, "%m", tm) ? b : "ERR", stdout); fputs("\n", stdout);
  fputs(strftime(b, sizeof b, "%d", tm) ? b : "ERR", stdout); fputs("\n", stdout);
  fputs(strftime(b, sizeof b, "%H", tm) ? b : "ERR", stdout); fputs("\n", stdout);
  fputs(strftime(b, sizeof b, "%M", tm) ? b : "ERR", stdout); fputs("\n", stdout);
  fputs(strftime(b, sizeof b, "%S", tm) ? b : "ERR", stdout); fputs("\n", stdout);
  fputs(strftime(b, sizeof b, "%y", tm) ? b : "ERR", stdout); fputs("\n", stdout);
  fputs(strftime(b, sizeof b, "%C", tm) ? b : "ERR", stdout); fputs("\n", stdout);
  fputs(strftime(b, sizeof b, "%j", tm) ? b : "ERR", stdout); fputs("\n", stdout);
  fputs(strftime(b, sizeof b, "%F", tm) ? b : "ERR", stdout); fputs("\n", stdout);
  fputs(strftime(b, sizeof b, "%D", tm) ? b : "ERR", stdout); fputs("\n", stdout);
  fputs(strftime(b, sizeof b, "%Y-%m-%dT%H:%M:%S", tm) ? b : "ERR", stdout); fputs("\n", stdout);
  return 0;
}
