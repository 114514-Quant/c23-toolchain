// FEATURES: libc.time.strftime
// MODE: run
// EXIT: 0
#include <stdio.h>
#include <time.h>

/* C23 7.27.5.1: if the output (including the NUL) does not fit, strftime
 * returns 0 and the array contents are indeterminate. */
int main(void) {
  time_t t = 1797292800;           /* 2026-12-15 00:00:00 */
  struct tm *tm = gmtime(&t);
  char b[16];
  if (tm == 0) return 1;
  /* "%Y-%m-%d" needs 11 bytes */
  if (strftime(b, 11, "%Y-%m-%d", tm) != 10) return 1;
  if (b[10] != '\0') return 2;
  if (strftime(b, 10, "%Y-%m-%d", tm) != 0) return 3;
  if (strftime(b, 0, "%Y", tm) != 0) return 4;
  /* empty format produces an empty string */
  if (strftime(b, sizeof b, "", tm) != 0) return 5;
  if (b[0] != '\0') return 6;
  /* the return value is the number of characters, excluding the NUL */
  if (strftime(b, sizeof b, "%%%%", tm) != 2) return 7;
  if (b[0] != '%' || b[1] != '%' || b[2] != '\0') return 8;
  return 0;
}
