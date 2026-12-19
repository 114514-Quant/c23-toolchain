#define _DEFAULT_SOURCE 1
// FEATURES: libc.time_posix.nanosleep
#include <errno.h>
#include <time.h>
#include <stdio.h>

/* nanosleep rejects tv_nsec outside [0, 999999999] with EINVAL. */
int main(void) {
  struct timespec req, rem;
  req.tv_sec = 0;
  req.tv_nsec = 2000000000L;   /* too large */
  if (nanosleep(&req, &rem) == 0) return 1;
  if (errno != EINVAL) return 2;
  req.tv_nsec = -1;            /* negative */
  if (nanosleep(&req, &rem) == 0) return 3;
  if (errno != EINVAL) return 4;
  printf("ok\n");
  return 0;
}
