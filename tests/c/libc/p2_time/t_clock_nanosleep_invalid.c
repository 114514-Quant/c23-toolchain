#define _DEFAULT_SOURCE 1
// FEATURES: libc.time_posix.clock_nanosleep
#include <errno.h>
#include <time.h>
#include <stdio.h>

/* clock_nanosleep reports errors as an error NUMBER (not -1/errno): EINVAL
 * for a bad interval or an unknown clock id. */
int main(void) {
  struct timespec req, rem;
  req.tv_sec = 0;
  req.tv_nsec = -1;
  if (clock_nanosleep(CLOCK_MONOTONIC, 0, &req, &rem) != EINVAL) return 1;
  req.tv_nsec = 0;
  if (clock_nanosleep((clockid_t) -1, 0, &req, &rem) != EINVAL) return 2;
  printf("ok\n");
  return 0;
}
