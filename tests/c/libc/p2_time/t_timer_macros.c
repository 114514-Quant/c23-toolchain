#define _DEFAULT_SOURCE 1
// FEATURES: libc.sys_time.timeradd libc.sys_time.timersub libc.sys_time.timercmp libc.sys_time.timerisset libc.sys_time.timerclear
#include <stdio.h>
#include <sys/time.h>

/* The BSD timer operations on struct timeval, with hand-computed results. */
int main(void) {
  struct timeval a, b, r;
  a.tv_sec = 1;  a.tv_usec = 900000;
  b.tv_sec = 0;  b.tv_usec = 200000;
  timeradd(&a, &b, &r);
  if (r.tv_sec != 2 || r.tv_usec != 100000) return 1;
  timersub(&a, &b, &r);
  if (r.tv_sec != 1 || r.tv_usec != 700000) return 2;
  if (!timercmp(&a, &b, >)) return 3;
  if (!timercmp(&b, &a, <)) return 4;
  if (!timerisset(&a)) return 5;
  timerclear(&r);
  if (r.tv_sec != 0 || r.tv_usec != 0) return 6;
  if (timerisset(&r)) return 7;
  printf("ok\n");
  return 0;
}
