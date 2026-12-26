#define _DEFAULT_SOURCE 1
// FEATURES: libc.sys_select.select libc.sys_select.fd_set
#include <sys/select.h>
#include "aux/pipe_util.h"
#include <stdio.h>
// FILES: aux/pipe_util.c

/* select on an empty pipe times out after the requested interval and the
 * kernel updates the timeout with the remaining time (about zero). */
int main(void) {
  int fds[2], n;
  fd_set r;
  struct timeval to;
  if (t_pipe(fds) != 0) return 1;
  FD_ZERO(&r);
  FD_SET(fds[0], &r);
  to.tv_sec = 0;
  to.tv_usec = 10000;   /* 10 ms */
  n = select(fds[0] + 1, &r, 0, 0, &to);
  if (n != 0) return 2;
  if (to.tv_sec != 0) return 3;
  if (FD_ISSET(fds[0], &r)) return 4;
  t_close(fds[0]);
  t_close(fds[1]);
  printf("ok\n");
  return 0;
}
