// FEATURES: libc.time.timespec_get libc.time.struct_timespec
// MODE: run
// EXIT: 0
#include <stdio.h>
#include <time.h>

/* TIME_MONOTONIC is supported (C23 7.27.2.5); it never goes backwards. */
int main(void) {
  struct timespec a, b;
  if (timespec_get(&a, TIME_MONOTONIC) != TIME_MONOTONIC) return 1;
  if (a.tv_nsec < 0 || a.tv_nsec > 999999999L) return 2;
  if (timespec_get(&b, TIME_MONOTONIC) != TIME_MONOTONIC) return 3;
  if (b.tv_sec < a.tv_sec) return 4;
  if (b.tv_sec == a.tv_sec && b.tv_nsec < a.tv_nsec) return 5;
  printf("ok\n");
  return 0;
}
