#define _DEFAULT_SOURCE 1
// FEATURES: libc.sys_select.select libc.sys_select.fd_set
#include <stdio.h>
#include <sys/select.h>
#include "aux/pipe_util.h"
// FILES: aux/pipe_util.c

/* A pipe with pending data is readable for select. */
int main(void) {
  fd_set r;
  struct timeval to;
  int fds[2], n;
  char buf[8] = "x";
  if (t_pipe(fds) != 0) return 1;
  if (t_write(fds[1], buf, 1) != 1) return 2;
  FD_ZERO(&r);
  FD_SET(fds[0], &r);
  to.tv_sec = 1;
  to.tv_usec = 0;
  n = select(fds[0] + 1, &r, 0, 0, &to);
  if (n != 1) return 3;
  if (!FD_ISSET(fds[0], &r)) return 4;
  if (t_read(fds[0], buf, 1) != 1) return 4;
  t_close(fds[0]);
  t_close(fds[1]);
  printf("ok\n");
  return 0;
}
