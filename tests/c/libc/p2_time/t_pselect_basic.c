#define _DEFAULT_SOURCE 1
// FEATURES: libc.sys_select.pselect libc.sys_select.select
#include <stdio.h>
#include <time.h>
#include <sys/select.h>
#include "aux/pipe_util.h"
// FILES: aux/pipe_util.c

/* pselect with a null sigmask behaves like select.  (Like select, the Linux
 * kernel writes the remaining time back into the timeout, so nothing is
 * asserted about it after the call.) */
int main(void) {
  int fds[2], n;
  fd_set r;
  struct timespec to;
  char buf[8] = "y";
  if (t_pipe(fds) != 0) return 1;
  if (t_write(fds[1], buf, 1) != 1) return 2;
  FD_ZERO(&r);
  FD_SET(fds[0], &r);
  to.tv_sec = 1;
  to.tv_nsec = 0;
  n = pselect(fds[0] + 1, &r, 0, 0, &to, 0);
  if (n != 1) return 3;
  if (!FD_ISSET(fds[0], &r)) return 4;
  if (t_read(fds[0], buf, 1) != 1) return 6;
  to.tv_sec = 0;
  to.tv_nsec = 5000000L;   /* 5 ms on an empty pipe */
  if (pselect(fds[0] + 1, &r, 0, 0, &to, 0) != 0) return 7;
  t_close(fds[0]);
  t_close(fds[1]);
  printf("ok\n");
  return 0;
}
