// FEATURES: libc.time.ctime libc.time.asctime
// MODE: run
// EXIT: 0
#include <stdio.h>
#include <string.h>
#include <time.h>

/* C23 7.29.3.2: ctime(timer) is asctime(localtime(timer)); TZ is UTC in the test
 * environment. (ctime_r is POSIX, not C23.) */
int main(void) {
  time_t t = 0;
  const char *r = ctime(&t);
  if (r == NULL) return 1;
  if (strcmp(r, "Thu Jan  1 00:00:00 1970\n") != 0) return 2;
  printf("ok\n");
  return 0;
}
