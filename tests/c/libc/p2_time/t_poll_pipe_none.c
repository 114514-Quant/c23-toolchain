#define _DEFAULT_SOURCE 1
// FEATURES: libc.poll.poll
#include <poll.h>
#include "aux/pipe_util.h"
#include <stdio.h>
// FILES: aux/pipe_util.c

/* poll on an empty pipe with timeout 0 reports nothing and clears revents. */
int main(void) {
  int fds[2], n;
  struct pollfd p;
  if (t_pipe(fds) != 0) return 1;
  p.fd = fds[0];
  p.events = POLLIN;
  p.revents = 0;
  n = poll(&p, 1, 0);
  if (n != 0) return 2;
  if (p.revents != 0) return 3;
  t_close(fds[0]);
  t_close(fds[1]);
  printf("ok\n");
  return 0;
}
