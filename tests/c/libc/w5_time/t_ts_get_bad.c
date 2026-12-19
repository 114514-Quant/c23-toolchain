// FEATURES: libc.time.timespec_get
// MODE: run
// EXIT: 0
#include <stdio.h>
#include <time.h>

/* C23 7.27.2.5: an unsupported base returns 0. */
int main(void) {
  struct timespec ts;
  if (timespec_get(&ts, 0) != 0) return 1;
  if (timespec_get(&ts, -1) != 0) return 2;
  if (timespec_get(&ts, 42) != 0) return 3;
  printf("ok\n");
  return 0;
}
