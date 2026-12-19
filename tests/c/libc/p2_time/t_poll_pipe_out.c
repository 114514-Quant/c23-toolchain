#define _DEFAULT_SOURCE 1
// FEATURES: libc.poll.poll libc.poll.POLLOUT
#include <poll.h>
#include "aux/pipe_util.h"
#include <stdio.h>
// FILES: aux/pipe_util.c

/* The write end of an empty pipe reports POLLOUT (POLLWRNORM synonym). */
int main(void) {
  int fds[2], n;
  struct pollfd p;
  if (t_pipe(fds) != 0) return 1;
  p.fd = fds[1];
  p.events = POLLOUT;
  p.revents = 0;
  n = poll(&p, 1, 0);
  if (n != 1) return 2;
  if (!(p.revents & POLLOUT)) return 3;
  t_close(fds[0]);
  t_close(fds[1]);
  printf("ok\n");
  return 0;
}
