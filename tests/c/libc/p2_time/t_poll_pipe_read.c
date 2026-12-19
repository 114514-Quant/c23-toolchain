#define _DEFAULT_SOURCE 1
// FEATURES: libc.poll.poll libc.poll.POLLIN
#include <poll.h>
#include "aux/pipe_util.h"
#include <stdio.h>
// FILES: aux/pipe_util.c

/* A pipe with pending data reports POLLIN (and POLLRDNORM, its synonym). */
int main(void) {
  int fds[2], n;
  struct pollfd p;
  char buf[8] = "z";
  if (t_pipe(fds) != 0) return 1;
  if (t_write(fds[1], buf, 1) != 1) return 2;
  p.fd = fds[0];
  p.events = POLLIN;
  p.revents = 0;
  n = poll(&p, 1, 0);
  if (n != 1) return 3;
  if (!(p.revents & POLLIN)) return 4;
  if (t_read(fds[0], buf, 1) != 1) return 5;
  t_close(fds[0]);
  t_close(fds[1]);
  printf("ok\n");
  return 0;
}
