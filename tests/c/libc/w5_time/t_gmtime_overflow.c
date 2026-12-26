// FEATURES: libc.time.gmtime libc.time.gmtime_r
// MODE: run
// EXIT: 0
#include <stdio.h>
#include <time.h>

/* C23 7.27.2.3/7.27.3.2: if the value cannot be represented in struct tm,
 * gmtime()/gmtime_r() return NULL. */
int main(void) {
  time_t huge = (time_t)9223372036854775807LL;
  time_t tiny = (time_t)-9223372036854775807LL - 1;
  struct tm b;
  if (gmtime(&huge) != 0) return 1;
  if (gmtime(&tiny) != 0) return 2;
  if (gmtime_r(&huge, &b) != 0) return 3;
  /* a representable value still works afterwards */
  {
    time_t t = 0;
    struct tm *tm = gmtime(&t);
    if (tm == 0) return 4;
    if (tm->tm_year != 70) return 5;
  }
  printf("ok\n");
  return 0;
}
