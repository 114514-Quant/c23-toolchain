// FEATURES: libc.time.gmtime_r libc.time.gmtime
// MODE: run
// EXIT: 0
#include <stdio.h>
#include <time.h>

/* C23 7.27.3.2: gmtime_r stores the result in the caller's struct and
 * returns it; two calls into distinct buffers stay independent. */
int main(void) {
  time_t t1 = 0, t2 = 86400;
  struct tm a, b;
  struct tm *r1 = gmtime_r(&t1, &a);
  struct tm *r2 = gmtime_r(&t2, &b);
  if (r1 != &a || r2 != &b) return 1;
  printf("%d %d\n", a.tm_year, a.tm_mday);
  printf("%d %d\n", b.tm_year, b.tm_mday);
  printf("%d %d\n", a.tm_wday, b.tm_wday);
  /* the static gmtime() buffer is a different object from both */
  struct tm *s = gmtime(&t1);
  if (s == &a || s == &b) return 2;
  printf("%d\n", s->tm_mday == a.tm_mday);
  return 0;
}
