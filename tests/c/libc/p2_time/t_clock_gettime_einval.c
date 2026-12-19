#define _DEFAULT_SOURCE 1
// FEATURES: libc.time_posix.clock_gettime
#include <stdio.h>
#include <time.h>
#include <errno.h>

/* clock_gettime with an unknown clock id fails with EINVAL and leaves the
 * output structure untouched. */
int main(void) {
  struct timespec ts;
  ts.tv_sec = 123;
  ts.tv_nsec = 456;
  if (clock_gettime((clockid_t) -1, &ts) == 0) return 1;
  if (errno != EINVAL) return 2;
  if (ts.tv_sec != 123 || ts.tv_nsec != 456) return 3;
  printf("ok\n");
  return 0;
}
