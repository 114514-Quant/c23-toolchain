// FEATURES: libc.time.timespec_getres libc.time.struct_timespec
// MODE: run
// EXIT: 0
#include <stdio.h>
#include <time.h>

/* C23 7.27.2.6: timespec_getres() stores the resolution of the clock and
 * returns the base; 0 for an unsupported base. */
int main(void) {
  struct timespec ts;
  ts.tv_sec = 12345; ts.tv_nsec = 1;
  if (timespec_getres(&ts, TIME_UTC) != TIME_UTC) return 1;
  if (ts.tv_sec != 0) return 2;
  if (ts.tv_nsec <= 0 || ts.tv_nsec > 999999999L) return 3;
  if (timespec_getres(&ts, TIME_MONOTONIC) != TIME_MONOTONIC) return 4;
  if (ts.tv_nsec <= 0 || ts.tv_nsec > 999999999L) return 5;
  /* unsupported base: returns 0 */
  if (timespec_getres(&ts, 0) != 0) return 6;
  if (timespec_getres(&ts, 42) != 0) return 7;
  printf("ok\n");
  return 0;
}
