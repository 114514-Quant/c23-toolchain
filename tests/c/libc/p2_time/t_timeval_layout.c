#define _DEFAULT_SOURCE 1
// FEATURES: libc.sys_time.struct_timeval
#include <stddef.h>
#include <stdio.h>
#include <sys/time.h>

/* struct timeval is the Linux x86-64 layout: 16 bytes, seconds (time_t =
 * long) at offset 0, microseconds (suseconds_t = long) at offset 8. */
int main(void) {
  suseconds_t s = -1;   /* suseconds_t is signed */
  if (s < 0) s = 1;
  if (sizeof(struct timeval) != 16) return 1;
  if (offsetof(struct timeval, tv_sec) != 0) return 2;
  if (offsetof(struct timeval, tv_usec) != 8) return 3;
  if (sizeof(suseconds_t) != 8) return 4;
  printf("ok\n");
  return 0;
}
