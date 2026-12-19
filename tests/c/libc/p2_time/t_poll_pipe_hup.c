#define _DEFAULT_SOURCE 1
// FEATURES: libc.poll.poll libc.poll.POLLHUP
#include <poll.h>
#include "aux/pipe_util.h"
#include <stdio.h>
// FILES: aux/pipe_util.c

/* After the write end is closed and the buffer drained, the read end reports
 * POLLHUP. */
int main(void) {
  int fds[2], n;
  struct pollfd p;
  char buf[8];
  if (t_pipe(fds) != 0) return 1;
  if (t_write(fds[1], "q", 1) != 1) return 2;
  if (t_read(fds[0], buf, 1) != 1) return 3;   /* drain */
  t_close(fds[1]);                             /* close write end */
  p.fd = fds[0];
  p.events = POLLIN;
  p.revents = 0;
  n = poll(&p, 1, 100);
  if (n != 1) return 4;
  if (!(p.revents & POLLHUP)) return 5;
  t_close(fds[0]);
  printf("ok\n");
  return 0;
}
