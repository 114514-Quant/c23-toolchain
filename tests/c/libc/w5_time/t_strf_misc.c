// FEATURES: libc.time.strftime
// MODE: run
#include <stdio.h>
#include <time.h>

/* %n %t %% %z %e and the E/O modifiers (same as plain in the C locale). */
int main(void) {
  time_t t = 1797292800 + 45296;   /* 2026-12-15 12:34:56 */
  struct tm *tm = gmtime(&t);
  char b[128];
  if (tm == 0) return 1;
  fputs(strftime(b, sizeof b, "a%nb%tc%%d", tm) ? b : "ERR", stdout);
  fputs("|", stdout);
  fputs(strftime(b, sizeof b, "%z", tm) ? b : "ERR", stdout);
  fputs("|", stdout);
  fputs(strftime(b, sizeof b, "%e", tm) ? b : "ERR", stdout);
  fputs("|", stdout);
  fputs(strftime(b, sizeof b, "%EY-%Od", tm) ? b : "ERR", stdout);
  fputs("\n", stdout);
  return 0;
}
