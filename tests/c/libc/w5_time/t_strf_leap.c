// FEATURES: libc.time.strftime
// MODE: run
#include <stdio.h>
#include <time.h>

/* 2024-02-29 (leap day, Thursday, day-of-year 59). */
int main(void) {
  time_t t = 1709164800;
  struct tm m, *tm = gmtime_r(&t, &m);
  char b[64];
  if (tm == 0) return 1;
  fputs(strftime(b, sizeof b, "%Y-%m-%d %j", tm) ? b : "ERR", stdout);
  fputs("\n", stdout);
  fputs(strftime(b, sizeof b, "%a %A %w %u", tm) ? b : "ERR", stdout);
  fputs("\n", stdout);
  return 0;
}
