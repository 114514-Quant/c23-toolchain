#define _DEFAULT_SOURCE 1
// FEATURES: libc.sys_select.select
#include <sys/select.h>
#include "aux/pipe_util.h"
#include <stdio.h>
// FILES: aux/pipe_util.c

/* The write end of an empty pipe is writable for select. */
int main(void) {
  int fds[2], n;
  fd_set w;
  struct timeval to;
  if (t_pipe(fds) != 0) return 1;
  FD_ZERO(&w);
  FD_SET(fds[1], &w);
  to.tv_sec = 1;
  to.tv_usec = 0;
  n = select(fds[1] + 1, 0, &w, 0, &to);
  if (n <= 0) return 2;
  if (!FD_ISSET(fds[1], &w)) return 3;
  t_close(fds[0]);
  t_close(fds[1]);
  printf("ok\n");
  return 0;
}
